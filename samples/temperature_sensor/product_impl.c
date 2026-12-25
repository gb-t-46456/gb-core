/* Handwritten device behavior for the generated temperature sensor contract. */
#include "gb_sample.h"

#include "gbcore/stack/device/gb_device.h"
#include "impl/product_impl.h"

static gb_device *g_device;
static int g_temp_c;
static int g_humidity;
static uint8_t g_temperature_unit;
static int g_battery;
static uint64_t g_last_update_ms;

static void notify_property(uint8_t service_iid, uint8_t property_iid)
{
    if (g_device) {
        (void)gb_device_notify_property(g_device, service_iid, property_iid);
    }
}

const char *get_1_1_FirmVersion(void) { return "1.0.0"; }

int16_t get_2_3_CurrentTemperature(void) { return (int16_t)g_temp_c; }

uint16_t get_2_4_CurrentHumidity(void) { return (uint16_t)g_humidity; }

uint8_t get_3_1_TemperatureUnit(void) { return g_temperature_unit; }
void set_3_1_TemperatureUnit(uint8_t value) { g_temperature_unit = value; }

uint8_t get_4_2_Battery(void) { return (uint8_t)g_battery; }

void gb_sample_app_setup(gb_device *device, void *user);
void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms);

void gb_sample_app_setup(gb_device *device, void *user)
{
    (void)user;
    g_device = device;
    g_temp_c = 23;
    g_humidity = 45;
    g_temperature_unit = 1; /* Degrees Celsius */
    g_battery = 100;
    g_last_update_ms = 0;
}

void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms)
{
    (void)device;
    (void)user;
    if (now_ms - g_last_update_ms < 5000) return;
    g_last_update_ms = now_ms;
    uint64_t step = now_ms / 5000;
    int new_temp = 21 + (int)(step % 5);              /* 21 .. 25 C */
    int new_hum = 42 + (int)((step / 2) % 7);         /* 42 .. 48 % */
    int new_battery = 100 - (int)(now_ms / 600000);   /* -1 % / 10 min */
    if (new_battery < 20) new_battery = 20;
    if (new_temp != g_temp_c) {
        g_temp_c = new_temp;
        notify_property(2, 3);
    }
    if (new_hum != g_humidity) {
        g_humidity = new_hum;
        notify_property(2, 4);
    }
    if (new_battery != g_battery) {
        g_battery = new_battery;
        notify_property(4, 2);
    }
}
