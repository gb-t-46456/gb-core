/* Sample device: electric curtain (electric-curtain template). */
#include "gb_sample.h"
#include "gb_sample_models.h"

#include "gbcore/gb_platform.h"

#include <stdio.h>

typedef struct curtain_device {
    gb_server *server;
    int position;          /* 0 closed .. 100 open */
    int target;
    int work_status;       /* 0 pause, 1 opening, 2 closing */
    uint64_t motor_start_ms;
    uint64_t last_step_ms;
    int position_step_acc; /* fractional position accumulator (1/1000 %) */
    bool overheat_reported;
} curtain_device;

static void set_firmware(gb_server *server)
{
    gb_value *firmware = gb_value_new_string("1.0.0");
    if (!firmware) return;
    (void)gb_server_set_property(server, 1, 1, firmware, false);
    gb_value_free(firmware);
}

static void set_u8(gb_server *server, uint8_t service, uint8_t prop, uint64_t v, bool report)
{
    gb_value value;
    value.type = GB_VALUE_UNSIGNED;
    value.as.u = v;
    (void)gb_server_set_property(server, service, prop, &value, report);
}

static void set_u16(gb_server *server, uint8_t service, uint8_t prop, uint64_t v, bool report)
{
    gb_value value;
    value.type = GB_VALUE_UNSIGNED;
    value.as.u = v;
    (void)gb_server_set_property(server, service, prop, &value, report);
}

static void curtain_publish(curtain_device *dev, bool report)
{
    set_u8(dev->server, 2, 1, (uint64_t)dev->work_status, report);
    set_u8(dev->server, 2, 7, (uint64_t)dev->position, report);
    set_u8(dev->server, 2, 8, (uint64_t)dev->target, report);
}

static void curtain_start(curtain_device *dev, int status, uint64_t now_ms)
{
    if (dev->work_status != status) {
        dev->work_status = status;
        dev->motor_start_ms = now_ms;
        dev->last_step_ms = now_ms;
        dev->position_step_acc = 0;
    }
    if (status == 1) dev->target = 100;
    else if (status == 2) dev->target = 0;
    curtain_publish(dev, true);
}

static uint16_t curtain_action_handler(void *user, uint8_t service_iid,
                                       uint8_t action_iid,
                                       const gb_value *const *inputs,
                                       size_t input_count,
                                       gb_value **outputs,
                                       size_t output_count)
{
    curtain_device *dev = (curtain_device *)user;
    gb_server *server = dev->server;
    (void)outputs;
    (void)output_count;
    if (service_iid != 2) return GB_FEEDBACK_ACTION_NOT_FOUND;
    uint64_t now_ms = gb_platform_monotonic_ms();
    switch (action_iid) {
    case 1: { /* curtain-control(input: motor-control) */
        if (input_count < 1 || !inputs[0]) return GB_FEEDBACK_FORMAT_ERROR;
        uint64_t control = 0;
        if (!gb_value_as_u64(inputs[0], &control)) return GB_FEEDBACK_VALUE_OUT_OF_RANGE;
        set_u8(server, 2, 2, control, false);
        switch (control) {
        case 0: /* pause */
            dev->work_status = 0;
            curtain_publish(dev, true);
            break;
        case 1: /* open */
            curtain_start(dev, 1, now_ms);
            break;
        case 2: /* close */
            curtain_start(dev, 2, now_ms);
            break;
        case 3: /* open/stop, close/stop toggle */
        case 4: /* start/stop toggle */
            if (dev->work_status != 0) {
                dev->work_status = 0;
                curtain_publish(dev, true);
            } else {
                curtain_start(dev, dev->position < 50 ? 1 : 2, now_ms);
            }
            break;
        case 5: /* shut down */
            dev->work_status = 0;
            curtain_publish(dev, true);
            break;
        default:
            return GB_FEEDBACK_VALUE_OUT_OF_RANGE;
        }
        return GB_FEEDBACK_SUCCESS;
    }
    case 2: { /* clear-travel */
        dev->work_status = 0;
        dev->position = 0;
        dev->target = 0;
        dev->position_step_acc = 0;
        set_u16(server, 2, 10, 0, true); /* travel-time cleared */
        curtain_publish(dev, true);
        return GB_FEEDBACK_SUCCESS;
    }
    case 3: { /* adjust-travel (simulated calibration) */
        dev->work_status = 0;
        dev->position = 0;
        dev->target = 0;
        dev->position_step_acc = 0;
        set_u16(server, 2, 10, 30, true); /* travel-time 30 s */
        curtain_publish(dev, true);
        return GB_FEEDBACK_SUCCESS;
    }
    case 4: { /* jog-control(input: jog-direction) */
        if (input_count < 1 || !inputs[0]) return GB_FEEDBACK_FORMAT_ERROR;
        uint64_t direction = 0;
        if (!gb_value_as_u64(inputs[0], &direction)) return GB_FEEDBACK_VALUE_OUT_OF_RANGE;
        set_u8(server, 2, 9, direction, false);
        if (direction == 1 && dev->position < 100) dev->position += 5;
        else if (direction == 2 && dev->position > 0) dev->position -= 5;
        if (dev->position > 100) dev->position = 100;
        if (dev->position < 0) dev->position = 0;
        dev->target = dev->position;
        dev->work_status = 0;
        curtain_publish(dev, true);
        return GB_FEEDBACK_SUCCESS;
    }
    default:
        return GB_FEEDBACK_ACTION_NOT_FOUND;
    }
}

static void curtain_setup(gb_server *server, void *user)
{
    curtain_device *dev = (curtain_device *)user;
    dev->server = server;
    dev->position = 0;
    dev->target = 0;
    dev->work_status = 0;
    set_firmware(server);
    set_u8(server, 2, 1, 0, false);   /* work-status */
    set_u8(server, 2, 2, 0, false);   /* motor-control */
    set_u8(server, 2, 3, 2, false);   /* curtain-speed: medium */
    set_u8(server, 2, 4, 50, false);  /* curtain-speed-value */
    set_u8(server, 2, 5, 0, false);   /* motor-reverse */
    set_u8(server, 2, 6, 0, false);   /* manual-mode */
    set_u8(server, 2, 7, 0, false);   /* current-position */
    set_u8(server, 2, 8, 0, false);   /* target-position */
    set_u8(server, 2, 9, 1, false);   /* jog-direction: up */
    set_u16(server, 2, 10, 30, false);/* travel-time: 30 s */
    set_u8(server, 2, 11, 0, false);  /* angle */
    (void)gb_server_set_property(server, 3, 1, &(gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 0 } }, false);
    (void)gb_server_set_action_handler(server, 2, 1, curtain_action_handler, dev);
    (void)gb_server_set_action_handler(server, 2, 2, curtain_action_handler, dev);
    (void)gb_server_set_action_handler(server, 2, 3, curtain_action_handler, dev);
    (void)gb_server_set_action_handler(server, 2, 4, curtain_action_handler, dev);
}

static void curtain_tick(gb_server *server, void *user, uint64_t now_ms)
{
    curtain_device *dev = (curtain_device *)user;
    if (dev->work_status == 0) return;
    uint64_t elapsed = now_ms - dev->last_step_ms;
    if (elapsed < 100) return;
    dev->last_step_ms = now_ms;
    uint64_t travel_ms = 30000;
    const gb_value *tv = gb_model_property_value_const(gb_server_model_const(server), 2, 10);
    uint64_t tv_raw = 30;
    if (tv && gb_value_as_u64(tv, &tv_raw) && tv_raw >= 1) travel_ms = tv_raw * 1000;
    if (travel_ms < 1000) travel_ms = 1000;
    /* Accumulate position change in thousandths of a percent. */
    uint64_t delta_ms = elapsed > 1000 ? 1000 : elapsed;
    int step = (int)((delta_ms * 100000u) / travel_ms);
    dev->position_step_acc += step;
    int whole = dev->position_step_acc / 1000;
    if (whole == 0) return;
    dev->position_step_acc -= whole * 1000;
    int direction = dev->work_status == 1 ? 1 : -1;
    int new_pos = dev->position + direction * whole;
    bool arrived = false;
    if (new_pos >= dev->target && direction > 0) { new_pos = dev->target; arrived = true; }
    if (new_pos <= dev->target && direction < 0) { new_pos = dev->target; arrived = true; }
    if (new_pos > 100) new_pos = 100;
    if (new_pos < 0) new_pos = 0;
    if (new_pos != dev->position) {
        dev->position = new_pos;
        set_u8(server, 2, 7, (uint64_t)dev->position, true);
    }
    if (arrived) {
        dev->work_status = 0;
        set_u8(server, 2, 1, 0, true);
        printf("[curtain] reached position %d%%\n", dev->position);
        fflush(stdout);
        return;
    }
    /* Overheat guard: stop if the motor runs continuously for 3x travel time + 60 s. */
    if (!dev->overheat_reported && now_ms - dev->motor_start_ms > travel_ms * 3 + 60000) {
        dev->overheat_reported = true;
        dev->work_status = 0;
        set_u8(server, 2, 1, 0, true);
        set_u8(server, 3, 1, 1, true); /* err-list: motor stall */
        (void)gb_server_emit_event(server, 3, 1, NULL);
    }
    if (now_ms - dev->motor_start_ms < travel_ms) dev->overheat_reported = false;
}

int main(int argc, char **argv)
{
    static curtain_device dev;
    gb_sample_device device;
    device.title = "Electric Curtain";
    device.model = gb_sample_model_curtain();
    device.setup = curtain_setup;
    device.tick = curtain_tick;
    device.user = &dev;
    return gb_sample_run(&device, argc, argv);
}
