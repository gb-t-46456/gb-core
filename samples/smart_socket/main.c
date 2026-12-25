/* Sample device: smart socket (smart-socket template). */
#include "gb_sample.h"
#include "gb_sample_models.h"

#include <stdio.h>

typedef struct socket_device {
    gb_server *server;
    bool on;
    uint16_t last_power;
    uint64_t last_power_update_ms;
} socket_device;

static void set_firmware(gb_server *server)
{
    gb_value *firmware = gb_value_new_string("1.0.0");
    if (!firmware) return;
    (void)gb_server_set_property(server, 1, 1, firmware, false);
    gb_value_free(firmware);
}

static void set_bool(gb_server *server, uint8_t service, uint8_t prop, bool v)
{
    gb_value value;
    value.type = GB_VALUE_BOOL;
    value.as.b = v;
    (void)gb_server_set_property(server, service, prop, &value, false);
}

static void set_u16(gb_server *server, uint8_t service, uint8_t prop, uint64_t v)
{
    gb_value value;
    value.type = GB_VALUE_UNSIGNED;
    value.as.u = v;
    (void)gb_server_set_property(server, service, prop, &value, false);
}

static uint16_t socket_action_handler(void *user, uint8_t service_iid,
                                      uint8_t action_iid,
                                      const gb_value *const *inputs,
                                      size_t input_count,
                                      gb_value **outputs,
                                      size_t output_count)
{
    socket_device *dev = (socket_device *)user;
    (void)inputs;
    (void)input_count;
    (void)outputs;
    (void)output_count;
    if (service_iid != 2 || action_iid != 1) return GB_FEEDBACK_ACTION_NOT_FOUND;
    dev->on = !dev->on;
    gb_value value;
    value.type = GB_VALUE_BOOL;
    value.as.b = dev->on;
    if (!gb_server_set_property(dev->server, 2, 1, &value, true))
        return GB_FEEDBACK_FORMAT_ERROR;
    return GB_FEEDBACK_SUCCESS;
}

static void socket_setup(gb_server *server, void *user)
{
    socket_device *dev = (socket_device *)user;
    dev->server = server;
    set_firmware(server);
    set_bool(server, 2, 1, false);      /* on */
    set_u16(server, 3, 1, 2);           /* default-power-on-status: memory */
    set_u16(server, 3, 2, 0);           /* alarm-type: normal */
    set_bool(server, 4, 1, true);       /* indicator-light-on-off */
    set_u16(server, 5, 1, 0);           /* current-power */
    set_bool(server, 6, 1, false);      /* child-lock-status */
    (void)gb_server_set_action_handler(server, 2, 1, socket_action_handler, dev);
}

static void socket_tick(gb_server *server, void *user, uint64_t now_ms)
{
    socket_device *dev = (socket_device *)user;
    if (now_ms - dev->last_power_update_ms < 1000) return;
    dev->last_power_update_ms = now_ms;
    const gb_value *current = gb_model_property_value_const(gb_server_model_const(server), 2, 1);
    if (current && current->type == GB_VALUE_BOOL) dev->on = current->as.b;
    uint16_t power = 0;
    if (dev->on) {
        /* Deterministic load profile: 300 W .. 1500 W in 100 W steps. */
        uint64_t slot = now_ms / 1000;
        power = (uint16_t)(300 + (slot % 13) * 100);
    }
    if (power != dev->last_power) {
        dev->last_power = power;
        gb_value value;
        value.type = GB_VALUE_UNSIGNED;
        value.as.u = power;
        (void)gb_server_set_property(server, 5, 1, &value, true);
    }
    /* Keep the on property in sync with direct property writes. */
    (void)dev;
}

int main(int argc, char **argv)
{
    static socket_device dev;
    gb_sample_device device;
    device.title = "Smart Socket";
    device.model = gb_sample_model_smart_socket();
    device.setup = socket_setup;
    device.tick = socket_tick;
    device.user = &dev;
    return gb_sample_run(&device, argc, argv);
}
