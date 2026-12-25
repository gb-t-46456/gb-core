/* Sample device: temperature and humidity sensor. */
#include "gb_sample.h"
#include "gb_sample_models.h"

#include <stdio.h>

typedef struct sensor_device {
    gb_server *server;
    int temp_c;
    int humidity;
    int battery;
    uint64_t last_update_ms;
} sensor_device;

static void set_firmware(gb_server *server)
{
    gb_value *firmware = gb_value_new_string("1.0.0");
    if (!firmware) return;
    (void)gb_server_set_property(server, 1, 1, firmware, false);
    gb_value_free(firmware);
}

static void set_i64(gb_server *server, uint8_t service, uint8_t prop, int64_t v)
{
    gb_value value;
    value.type = GB_VALUE_SIGNED;
    value.as.i = v;
    (void)gb_server_set_property(server, service, prop, &value, false);
}

static void set_u8(gb_server *server, uint8_t service, uint8_t prop, uint64_t v)
{
    gb_value value;
    value.type = GB_VALUE_UNSIGNED;
    value.as.u = v;
    (void)gb_server_set_property(server, service, prop, &value, false);
}

static void sensor_setup(gb_server *server, void *user)
{
    sensor_device *dev = (sensor_device *)user;
    dev->server = server;
    dev->temp_c = 23;
    dev->humidity = 45;
    dev->battery = 100;
    set_firmware(server);
    set_i64(server, 2, 3, dev->temp_c);    /* current-temperature (1 C steps) */
    set_i64(server, 2, 4, dev->humidity);  /* current-humidity */
    set_u8(server, 3, 1, 1);               /* temperature-unit: C */
    set_u8(server, 4, 2, (uint64_t)dev->battery);
}

static void sensor_tick(gb_server *server, void *user, uint64_t now_ms)
{
    sensor_device *dev = (sensor_device *)user;
    if (now_ms - dev->last_update_ms < 5000) return;
    dev->last_update_ms = now_ms;
    uint64_t step = now_ms / 5000;
    int new_temp = 21 + (int)(step % 5);       /* 21 .. 25 C */
    int new_hum = 42 + (int)((step / 2) % 7);  /* 42 .. 48 % */
    int new_battery = 100 - (int)(now_ms / 600000); /* -1 % / 10 min */
    if (new_battery < 20) new_battery = 20;
    if (new_temp != dev->temp_c) {
        dev->temp_c = new_temp;
        gb_value value;
        value.type = GB_VALUE_SIGNED;
        value.as.i = new_temp;
        (void)gb_server_set_property(server, 2, 3, &value, true);
    }
    if (new_hum != dev->humidity) {
        dev->humidity = new_hum;
        gb_value value;
        value.type = GB_VALUE_SIGNED;
        value.as.i = new_hum;
        (void)gb_server_set_property(server, 2, 4, &value, true);
    }
    if (new_battery != dev->battery) {
        dev->battery = new_battery;
        gb_value value;
        value.type = GB_VALUE_UNSIGNED;
        value.as.u = (uint64_t)new_battery;
        (void)gb_server_set_property(server, 4, 2, &value, true);
    }
}

int main(int argc, char **argv)
{
    static sensor_device dev;
    gb_sample_device device;
    device.title = "Temperature & Humidity Sensor";
    device.model = gb_sample_model_temperature_sensor();
    device.setup = sensor_setup;
    device.tick = sensor_tick;
    device.user = &dev;
    return gb_sample_run(&device, argc, argv);
}
