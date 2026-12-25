/* Handwritten device behavior for the generated lighting product contract. */
#include "gb_sample.h"

#include "gbcore/stack/device/gb_device.h"
#include "impl/product_impl.h"

#include <stdio.h>

static gb_device *g_device;
static bool g_light_on_off;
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

bool get_2_1_LightOnOff(void) { return g_light_on_off; }
void set_2_1_LightOnOff(bool value) { g_light_on_off = value; }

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
    g_light_on_off = !g_light_on_off;
    notify_property(2, 1);
}

void invoke_2_2_DevIdentify(void)
{
    printf("[lighting] identify: blinking light\n");
    fflush(stdout);
}

uint16_t get_3_1_ErrList(void) { return g_err_list; }

void gb_sample_app_setup(gb_device *device, void *user);
void gb_sample_app_setup(gb_device *device, void *user)
{
    (void)user;
    g_device = device;
    g_light_on_off = false;
    g_brightness = 100;
    g_light_on_gradient_time = 0;
    g_light_off_gradient_time = 0;
    g_trans_time = 5;
    g_default_power_on_status = 2;
    g_wall_switch_enabled = true;
    g_err_list = 0;
}
