/* Sample device: dimmable lighting (dimming-lighting template). */
#include "gb_sample.h"
#include "gb_sample_models.h"

#include <stdio.h>

static uint16_t lighting_action_handler(void *user, uint8_t service_iid,
                                        uint8_t action_iid,
                                        const gb_value *const *inputs,
                                        size_t input_count,
                                        gb_value **outputs,
                                        size_t output_count)
{
    gb_server *server = (gb_server *)user;
    (void)inputs;
    (void)input_count;
    (void)outputs;
    (void)output_count;
    if (service_iid != 2) return GB_FEEDBACK_ACTION_NOT_FOUND;
    switch (action_iid) {
    case 1: { /* toggle */
        const gb_value *current = gb_model_property_value_const(gb_server_model_const(server), 2, 2);
        bool next = true;
        if (current && current->type == GB_VALUE_BOOL) next = !current->as.b;
        gb_value value;
        value.type = GB_VALUE_BOOL;
        value.as.b = next;
        return gb_server_set_property(server, 2, 2, &value, true)
                   ? GB_FEEDBACK_SUCCESS : GB_FEEDBACK_FORMAT_ERROR;
    }
    case 2: /* dev-identify */
        printf("[lighting] identify: blinking light\n");
        fflush(stdout);
        return GB_FEEDBACK_SUCCESS;
    default:
        return GB_FEEDBACK_ACTION_NOT_FOUND;
    }
}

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

static void set_u8(gb_server *server, uint8_t service, uint8_t prop, uint64_t v)
{
    gb_value value;
    value.type = GB_VALUE_UNSIGNED;
    value.as.u = v;
    (void)gb_server_set_property(server, service, prop, &value, false);
}

static void set_i64(gb_server *server, uint8_t service, uint8_t prop, int64_t v)
{
    gb_value value;
    value.type = GB_VALUE_SIGNED;
    value.as.i = v;
    (void)gb_server_set_property(server, service, prop, &value, false);
}

static void lighting_setup(gb_server *server, void *user)
{
    (void)user;
    set_firmware(server);
    set_bool(server, 2, 1, false);       /* light-on-off */
    set_u8(server, 2, 2, 100);           /* brightness */
    set_i64(server, 2, 3, 0);            /* light-on-gradient-time (0.1 s units) */
    set_i64(server, 2, 4, 0);            /* light-off-gradient-time */
    set_i64(server, 2, 5, 5);            /* trans-time 0.5 s */
    set_u8(server, 2, 6, 2);             /* default-power-on-status: power-off memory */
    set_bool(server, 2, 7, true);        /* wall-switch-enabled */
    set_u8(server, 3, 1, 0);             /* err-list */
    (void)gb_server_set_action_handler(server, 2, 1, lighting_action_handler, server);
    (void)gb_server_set_action_handler(server, 2, 2, lighting_action_handler, server);
}

int main(int argc, char **argv)
{
    gb_sample_device device;
    device.title = "Dimmable Lighting";
    device.model = gb_sample_model_lighting();
    device.setup = lighting_setup;
    device.tick = NULL;
    device.user = NULL;
    return gb_sample_run(&device, argc, argv);
}
