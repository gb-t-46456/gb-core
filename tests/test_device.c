#include "test_util.h"

#include "gbcore/stack/device/gb_device.h"
#include <gbcore/model/gb_model.h>
#include "gbcore/stack/server/gb_server.h"

#include "impl/product_impl.h"
#include "product/ProductCreate.h"

#include "gb_server_internal.h"

#include <string.h>

/* Handwritten behavior for the generated lighting contract. The generated
 * product contract and device are exercised together against a real server. */
static gb_device *g_device;
static bool g_light_on;
static uint8_t g_brightness;
static uint16_t g_light_on_gradient_time;
static uint16_t g_light_off_gradient_time;
static uint16_t g_trans_time;
static uint8_t g_default_power_on_status;
static bool g_wall_switch_enabled;
static uint16_t g_err_list;

static void notify_property(uint8_t service_iid, uint8_t property_iid)
{
    if (g_device) {
        (void)gb_device_notify_property(g_device, service_iid, property_iid);
    }
}

const char *get_1_1_FirmVersion(void) { return "1.0.0"; }
bool get_2_1_LightOnOff(void) { return g_light_on; }
void set_2_1_LightOnOff(bool value) { g_light_on = value; }
uint8_t get_2_2_Brightness(void) { return g_brightness; }
void set_2_2_Brightness(uint8_t value) { g_brightness = value; }
uint16_t get_2_3_LightOnGradientTime(void) { return g_light_on_gradient_time; }
void set_2_3_LightOnGradientTime(uint16_t value) { g_light_on_gradient_time = value; }
uint16_t get_2_4_LightOffGradientTime(void) { return g_light_off_gradient_time; }
void set_2_4_LightOffGradientTime(uint16_t value) { g_light_off_gradient_time = value; }
uint16_t get_2_5_TransTime(void) { return g_trans_time; }
void set_2_5_TransTime(uint16_t value) { g_trans_time = value; }
uint8_t get_2_6_DefaultPowerOnStatus(void) { return g_default_power_on_status; }
void set_2_6_DefaultPowerOnStatus(uint8_t value) { g_default_power_on_status = value; }
bool get_2_7_WallSwitchEnabled(void) { return g_wall_switch_enabled; }
void set_2_7_WallSwitchEnabled(bool value) { g_wall_switch_enabled = value; }
void invoke_2_1_Toggle(void)
{
    g_light_on = !g_light_on;
    notify_property(2, 1);
}
void invoke_2_2_DevIdentify(void) {}
uint16_t get_3_1_ErrList(void) { return g_err_list; }

static void discard_send(void *user, const gb_peer *to,
                         const uint8_t *data, size_t len)
{
    (void)user; (void)to; (void)data; (void)len;
}

static const gb_action_handler *find_handler(const gb_server *server,
                                             uint8_t service_iid,
                                             uint8_t action_iid)
{
    for (size_t i = 0; i < GB_SERVER_MAX_ACTION_HANDLERS; ++i) {
        const gb_action_handler *h = &server->handlers[i];
        if (h->in_use && h->service_iid == service_iid &&
            h->action_iid == action_iid) {
            return h;
        }
    }
    return NULL;
}

int main(void)
{
    GbProduct *probe = GbProduct_Create("0000000000000000000000");
    CHECK(probe != NULL);
    if (!probe) return test_summary("test_device");

    gb_server_config config;
    gb_server_config_init_from_product(&config, probe,
                                      "Device Test Lighting");
    GbProduct_Delete(probe);
    memset(config.did, 0x11, 11);
    gb_device *device = gb_device_create(&config, GbProduct_Create,
                                         NULL, discard_send);
    CHECK(device != NULL);
    CHECK(gb_device_product(device) != NULL);
    gb_server *server = gb_device_server(device);
    CHECK(server != NULL);
    if (!device || !server) {
        gb_device_destroy(device);
        return test_summary("test_device");
    }
    g_device = device;

    g_light_on = false;
    g_brightness = 100;
    g_light_on_gradient_time = 0;
    g_light_off_gradient_time = 0;
    g_trans_time = 5;
    g_default_power_on_status = 2;
    g_wall_switch_enabled = true;
    g_err_list = 0;

    CHECK(gb_device_sync_properties(device));

    const gb_value *v = gb_server_get_property_value_const(server, 2, 2);
    CHECK(v != NULL && v->type == GB_VALUE_UNSIGNED);
    CHECK_INT_EQ(v ? v->as.u : 0, 100);

    v = gb_server_get_property_value_const(server, 1, 1);
    CHECK(v != NULL && v->type == GB_VALUE_STRING);
    if (v) {
        size_t len = 0;
        const char *fw = gb_value_string(v, &len);
        CHECK(len == 5 && memcmp(fw, "1.0.0", 5) == 0);
    }

    /* Getter hook routes through generated onGet and GbProduct validation. */
    gb_value *live = server->property_getter(server->property_user, 2, 2);
    CHECK(live != NULL && live->type == GB_VALUE_UNSIGNED);
    CHECK_INT_EQ(live ? live->as.u : 0, 100);
    gb_value_free(live);

    /* Setter hook routes through generated onSet and updates application state. */
    gb_value *write_value = gb_value_new_unsigned(55);
    CHECK_INT_EQ(server->property_setter(server->property_user, 2, 2,
                                         write_value), GB_FEEDBACK_SUCCESS);
    gb_value_free(write_value);
    CHECK_INT_EQ(g_brightness, 55);
    live = server->property_getter(server->property_user, 2, 2);
    CHECK(live != NULL && live->type == GB_VALUE_UNSIGNED);
    CHECK_INT_EQ(live ? live->as.u : 0, 55);
    gb_value_free(live);

    /* Unknown/read-only property write returns a GB feedback code. */
    write_value = gb_value_new_string("1.1.0");
    CHECK_INT_EQ(server->property_setter(server->property_user, 1, 1,
                                         write_value),
                 GB_FEEDBACK_PROPERTY_NOT_WRITABLE);
    gb_value_free(write_value);

    /* Action handler routes through generated onInvoke, and the application's
     * notify call flows through GbProduct back into the GB model. */
    const gb_action_handler *toggle = find_handler(server, 2, 1);
    CHECK(toggle != NULL && toggle->fn != NULL);
    if (toggle) {
        CHECK_INT_EQ(toggle->fn(toggle->user, 2, 1, NULL, 0, NULL, 0),
                     GB_FEEDBACK_SUCCESS);
    }
    CHECK(g_light_on);
    v = gb_server_get_property_value_const(server, 2, 1);
    CHECK(v != NULL && v->type == GB_VALUE_BOOL && v->as.b);

    /* Direct application-side notify reports a changed value. */
    g_brightness = 77;
    CHECK(gb_device_notify_property(device, 2, 2));
    v = gb_server_get_property_value_const(server, 2, 2);
    CHECK(v != NULL && v->type == GB_VALUE_UNSIGNED);
    CHECK_INT_EQ(v ? v->as.u : 0, 77);
    CHECK(!gb_device_notify_property(device, 9, 9));

    g_device = NULL;
    gb_device_destroy(device); /* also destroys the owned server */
    return test_summary("test_device");
}
