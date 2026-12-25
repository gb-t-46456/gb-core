/* Handwritten device behavior for the generated smart socket product contract. */
#include "gb_sample.h"

#include "gbcore/stack/device/gb_device.h"
#include "impl/product_impl.h"

static gb_device *g_device;
static bool g_on;
static uint8_t g_default_power_on_status;
static uint8_t g_alarm_type;
static bool g_indicator_light_on_off;
static uint16_t g_current_power;
static bool g_child_lock_status;
static uint64_t g_last_power_update_ms;

static void notify_property(uint8_t service_iid, uint8_t property_iid)
{
    if (g_device) {
        (void)gb_device_notify_property(g_device, service_iid, property_iid);
    }
}

const char *get_1_1_FirmVersion(void) { return "1.0.0"; }

bool get_2_1_On(void) { return g_on; }
void set_2_1_On(bool value) { g_on = value; }

void invoke_2_1_Toggle(void)
{
    g_on = !g_on;
    notify_property(2, 1);
}

uint8_t get_3_1_DefaultPowerOnStatus(void) { return g_default_power_on_status; }
void set_3_1_DefaultPowerOnStatus(uint8_t value) { g_default_power_on_status = value; }

uint8_t get_3_2_AlarmType(void) { return g_alarm_type; }

bool get_4_1_IndicatorLightOnOff(void) { return g_indicator_light_on_off; }
void set_4_1_IndicatorLightOnOff(bool value) { g_indicator_light_on_off = value; }

uint16_t get_5_1_CurrentPower(void) { return g_current_power; }

bool get_6_1_ChildLockStatus(void) { return g_child_lock_status; }
void set_6_1_ChildLockStatus(bool value) { g_child_lock_status = value; }

void gb_sample_app_setup(gb_device *device, void *user);
void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms);

void gb_sample_app_setup(gb_device *device, void *user)
{
    (void)user;
    g_device = device;
    g_on = false;
    g_default_power_on_status = 2;
    g_alarm_type = 0;
    g_indicator_light_on_off = true;
    g_current_power = 0;
    g_child_lock_status = false;
    g_last_power_update_ms = 0;
}

void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms)
{
    (void)device;
    (void)user;
    if (now_ms - g_last_power_update_ms < 1000) return;
    g_last_power_update_ms = now_ms;
    uint16_t power = 0;
    if (g_on) {
        /* Deterministic load profile: 300 W .. 1500 W in 100 W steps. */
        uint64_t slot = now_ms / 1000;
        power = (uint16_t)(300 + (slot % 13) * 100);
    }
    if (power != g_current_power) {
        g_current_power = power;
        notify_property(5, 1);
    }
}
