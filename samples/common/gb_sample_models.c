/* Auto-generated from standard device templates (dimming-lighting, smart-socket,
 * temperature-humidity-sensor, electric-curtain).  Descriptions use en-US ASCII
 * text so the sample sources stay portable without a UTF-8 encoding flag. */
#include "gb_sample_models.h"

#include <stddef.h>

static const gb_value_list_entry lighting_s2_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Off" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "On" }
};
static const int64_t lighting_s2_p2_range[] = { 1LL, 100LL, 1LL };
static const int64_t lighting_s2_p3_range[] = { 0LL, 60000LL, 1LL };
static const int64_t lighting_s2_p4_range[] = { 0LL, 60000LL, 1LL };
static const int64_t lighting_s2_p5_range[] = { 0LL, 60000LL, 1LL };
static const gb_value_list_entry lighting_s2_p6_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 0u } }, -1, "Off at power-on" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "On at power-on" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Power-off memory" }
};
static const gb_value_list_entry lighting_s2_p7_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Off" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "On" }
};
static const gb_value_list_entry lighting_s3_p1_vlist[] = {
    { NULL, 0, "Overvoltage" },
    { NULL, 1, "Overcurrent" },
    { NULL, 2, "Undervoltage" },
    { NULL, 3, "Undercurrent" },
    { NULL, 4, "Overload" },
    { NULL, 5, "Light source open circuit" },
    { NULL, 6, "Light source short circuit" },
    { NULL, 7, "Overtemperature" },
    { NULL, 8, "Internal communication fault" },
    { NULL, 15, "Other fault" }
};
static const gb_value_list_entry smart_socket_s2_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Off" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "On" }
};
static const gb_value_list_entry smart_socket_s3_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 0u } }, -1, "Off at power-on" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "On at power-on" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Power-off memory" }
};
static const gb_value_list_entry smart_socket_s3_p2_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 0u } }, -1, "Normal" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "Overtemperature" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Overload" }
};
static const gb_value_list_entry smart_socket_s4_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Off" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "On" }
};
static const int64_t smart_socket_s5_p1_range[] = { 0LL, 3800LL, 1LL };
static const gb_value_list_entry smart_socket_s6_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Unlock" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "Lock" }
};
static const int64_t temperature_sensor_s2_p3_range[] = { -40LL, 100LL, 1LL };
static const int64_t temperature_sensor_s2_p4_range[] = { 0LL, 100LL, 1LL };
static const gb_value_list_entry temperature_sensor_s3_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "Degrees Celsius" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "degF" }
};
static const int64_t temperature_sensor_s4_p2_range[] = { 0LL, 100LL, 1LL };
static const gb_value_list_entry curtain_s2_p1_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 0u } }, -1, "Pause" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "Opening" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Closing" }
};
static const gb_value_list_entry curtain_s2_p2_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 0u } }, -1, "Pause" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "Open" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Close" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 3u } }, -1, "Open/stop, close/stop" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 4u } }, -1, "Start/stop" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 5u } }, -1, "Shut down" }
};
static const gb_value_list_entry curtain_s2_p3_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "Low speed" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Medium speed" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 3u } }, -1, "High speed" }
};
static const int64_t curtain_s2_p4_range[] = { 0LL, 100LL, 1LL };
static const gb_value_list_entry curtain_s2_p5_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Off" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "On" }
};
static const gb_value_list_entry curtain_s2_p6_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = false } }, -1, "Off" },
    { &(const gb_value){ .type = GB_VALUE_BOOL, .as = { .b = true } }, -1, "On" }
};
static const int64_t curtain_s2_p7_range[] = { 0LL, 100LL, 1LL };
static const int64_t curtain_s2_p8_range[] = { 0LL, 100LL, 1LL };
static const gb_value_list_entry curtain_s2_p9_vlist[] = {
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 1u } }, -1, "Up" },
    { &(const gb_value){ .type = GB_VALUE_UNSIGNED, .as = { .u = 2u } }, -1, "Down" }
};
static const int64_t curtain_s2_p10_range[] = { 0LL, 480LL, 1LL };
static const int64_t curtain_s2_p11_range[] = { 0LL, 180LL, 1LL };
static const gb_value_list_entry curtain_s3_p1_vlist[] = {
    { NULL, 0, "Motor stall" }
};

const gb_model_def *gb_sample_model_lighting(void)
{
    static const gb_property_def s1_props[] = {
        { 1, 1, "urn:gb-t-46456:property:firm-version:00000005:gb:dimming-lighting:1", "Firmware version", 1, GB_FORMAT_STRING, NULL, 0, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s2_props[] = {
        { 1, 2, "urn:gb-t-46456:property:light-on-off:0000006e:gb:dimming-lighting:1", "Lighting switch", 7, GB_FORMAT_BOOL, lighting_s2_p1_vlist, 2, NULL, 0, NULL, 0.0, -1 },
        { 2, 2, "urn:gb-t-46456:property:brightness:0000006f:gb:dimming-lighting:1", "Lighting brightness", 7, GB_FORMAT_UINT8, NULL, 0, lighting_s2_p2_range, 3, "%", 0.0, -1 },
        { 3, 2, "urn:gb-t-46456:property:light-on-gradient-time:00004a3a:gb:dimming-lighting:1", "Light-on fade-in duration", 7, GB_FORMAT_SCALED16, NULL, 0, lighting_s2_p3_range, 3, "s", 0.1, -1 },
        { 4, 2, "urn:gb-t-46456:property:light-off-gradient-time:00004a3b:gb:dimming-lighting:1", "Light fade-out duration", 7, GB_FORMAT_SCALED16, NULL, 0, lighting_s2_p4_range, 3, "s", 0.1, -1 },
        { 5, 2, "urn:gb-t-46456:property:trans-time:00000070:gb:dimming-lighting:1", "Fade duration", 7, GB_FORMAT_SCALED16, NULL, 0, lighting_s2_p5_range, 3, "s", 0.1, -1 },
        { 6, 2, "urn:gb-t-46456:property:default-power-on-status:00004a42:gb:dimming-lighting:1", "Default power-on state", 7, GB_FORMAT_UINT8, lighting_s2_p6_vlist, 3, NULL, 0, NULL, 0.0, -1 },
        { 7, 2, "urn:gb-t-46456:property:wall-switch-enabled:00004a43:gb:dimming-lighting:1", "Wall switch toggle mode enable", 7, GB_FORMAT_BOOL, lighting_s2_p7_vlist, 2, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_action_def s2_actions[] = {
        { 1, 2, "urn:gb-t-46456:action:toggle:00000068:gb:dimming-lighting:1", "On-off state toggle", NULL, 0, NULL, 0 },
        { 2, 2, "urn:gb-t-46456:action:dev-identify:00004a39:gb:dimming-lighting:1", "Device identification", NULL, 0, NULL, 0 }
    };
    static const gb_property_def s3_props[] = {
        { 1, 3, "urn:gb-t-46456:property:err-list:00004a46:gb:dimming-lighting:1", "Fault list", 5, GB_FORMAT_BITMASK16, lighting_s3_p1_vlist, 10, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_service_def services[] = {
        { 1, "urn:gb-t-46456:service:device-info:00000000:gb:dimming-lighting:1", "Product information", s1_props, 1, NULL, 0, NULL, 0 },
        { 2, "urn:gb-t-46456:service:dimmer-light:000007d1:gb:dimming-lighting:1", "Dimmable light", s2_props, 7, s2_actions, 2, NULL, 0 },
        { 3, "urn:gb-t-46456:service:fault-alert:000007d7:gb:dimming-lighting:1", "Faults and alerts", s3_props, 1, NULL, 0, NULL, 0 }
    };
    static const gb_model_def model = { "urn:gb-t-46456:device:dimming-lighting:00000000:gb:dimming-lighting:1", "Dimmable Lighting", services, sizeof(services) / sizeof(services[0]) };
    return &model;
}

const gb_model_def *gb_sample_model_smart_socket(void)
{
    static const gb_property_def s1_props[] = {
        { 1, 1, "urn:gb-t-46456:property:firm-version:00000005:gb:smart-socket:1", "Firmware version", 1, GB_FORMAT_STRING, NULL, 0, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s2_props[] = {
        { 1, 2, "urn:gb-t-46456:property:on:00000065:gb:smart-socket:1", "On-off", 7, GB_FORMAT_BOOL, smart_socket_s2_p1_vlist, 2, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_action_def s2_actions[] = {
        { 1, 2, "urn:gb-t-46456:action:toggle:00000068:gb:smart-socket:1", "On-off state toggle", NULL, 0, NULL, 0 }
    };
    static const gb_property_def s3_props[] = {
        { 1, 3, "urn:gb-t-46456:property:default-power-on-status:00004a42:gb:smart-socket:1", "Default power-on state", 7, GB_FORMAT_UINT8, smart_socket_s3_p1_vlist, 3, NULL, 0, NULL, 0.0, -1 },
        { 2, 3, "urn:gb-t-46456:property:alarm-type:00008efa:gb:smart-socket:1", "Alarm type", 5, GB_FORMAT_UINT8, smart_socket_s3_p2_vlist, 3, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s4_props[] = {
        { 1, 4, "urn:gb-t-46456:property:indicator-light-on-off:00000071:gb:smart-socket:1", "Indicator light switch", 7, GB_FORMAT_BOOL, smart_socket_s4_p1_vlist, 2, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s5_props[] = {
        { 1, 5, "urn:gb-t-46456:property:current-power:00008ef9:gb:smart-socket:1", "Current power", 5, GB_FORMAT_UINT16, NULL, 0, smart_socket_s5_p1_range, 3, "W", 0.0, -1 }
    };
    static const gb_property_def s6_props[] = {
        { 1, 6, "urn:gb-t-46456:property:child-lock-status:00000067:gb:smart-socket:1", "Child lock", 7, GB_FORMAT_BOOL, smart_socket_s6_p1_vlist, 2, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_service_def services[] = {
        { 1, "urn:gb-t-46456:service:device-info:00000000:gb:smart-socket:1", "Product information", s1_props, 1, NULL, 0, NULL, 0 },
        { 2, "urn:gb-t-46456:service:on-off:00000001:gb:smart-socket:1", "On-off", s2_props, 1, s2_actions, 1, NULL, 0 },
        { 3, "urn:gb-t-46456:service:smart-socket:00001401:gb:smart-socket:1", "Smart socket", s3_props, 2, NULL, 0, NULL, 0 },
        { 4, "urn:gb-t-46456:service:indicator-light:00000009:gb:smart-socket:1", "Indicator light", s4_props, 1, NULL, 0, NULL, 0 },
        { 5, "urn:gb-t-46456:service:power-statistics:00001402:gb:smart-socket:1", "Energy statistics", s5_props, 1, NULL, 0, NULL, 0 },
        { 6, "urn:gb-t-46456:service:child-lock:00000002:gb:smart-socket:1", "Child lock", s6_props, 1, NULL, 0, NULL, 0 }
    };
    static const gb_model_def model = { "urn:gb-t-46456:device:smart-socket:00006c30:gb:smart-socket:1", "Smart Socket", services, sizeof(services) / sizeof(services[0]) };
    return &model;
}

const gb_model_def *gb_sample_model_temperature_sensor(void)
{
    static const gb_property_def s1_props[] = {
        { 1, 1, "urn:gb-t-46456:property:firm-version:00000005:gb:temperature-humidity-sensor:1", "Firmware version", 1, GB_FORMAT_STRING, NULL, 0, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s2_props[] = {
        { 3, 2, "urn:gb-t-46456:property:current-temperature:00000068:gb:temperature-humidity-sensor:1", "Current temperature", 5, GB_FORMAT_SCALED16, NULL, 0, temperature_sensor_s2_p3_range, 3, "C", 1.0, -1 },
        { 4, 2, "urn:gb-t-46456:property:current-humidity:00000069:gb:temperature-humidity-sensor:1", "Current humidity", 5, GB_FORMAT_SCALED16, NULL, 0, temperature_sensor_s2_p4_range, 3, "%", 1.0, -1 }
    };
    static const gb_property_def s3_props[] = {
        { 1, 3, "urn:gb-t-46456:property:temperature-unit:0000714a:gb:temperature-humidity-sensor:1", "Temperature display unit", 7, GB_FORMAT_UINT8, temperature_sensor_s3_p1_vlist, 2, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s4_props[] = {
        { 2, 4, "urn:gb-t-46456:property:battery:0000006a:gb:temperature-humidity-sensor:1", "Battery level", 5, GB_FORMAT_UINT8, NULL, 0, temperature_sensor_s4_p2_range, 3, "%", 0.0, -1 }
    };
    static const gb_service_def services[] = {
        { 1, "urn:gb-t-46456:service:device-info:00000000:gb:temperature-humidity-sensor:1", "Product information", s1_props, 1, NULL, 0, NULL, 0 },
        { 2, "urn:gb-t-46456:service:environment-data:00000006:gb:temperature-humidity-sensor:1", "Environmental parameters", s2_props, 2, NULL, 0, NULL, 0 },
        { 3, "urn:gb-t-46456:service:display-unit:00001000:gb:temperature-humidity-sensor:1", "Product display unit", s3_props, 1, NULL, 0, NULL, 0 },
        { 4, "urn:gb-t-46456:service:battery:00000005:gb:temperature-humidity-sensor:1", "Battery", s4_props, 1, NULL, 0, NULL, 0 }
    };
    static const gb_model_def model = { "urn:gb-t-46456:device:temperature-humidity-sensor:00005730:gb:temperature-humidity-sensor:1", "Temperature & Humidity Sensor", services, sizeof(services) / sizeof(services[0]) };
    return &model;
}

const gb_model_def *gb_sample_model_curtain(void)
{
    static const gb_property_def s1_props[] = {
        { 1, 1, "urn:gb-t-46456:property:firm-version:00000005:gb:electric-curtain:1", "Firmware version", 1, GB_FORMAT_STRING, NULL, 0, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_property_def s2_props[] = {
        { 1, 2, "urn:gb-t-46456:property:work-status:0000396d:gb:electric-curtain:1", "Work status", 5, GB_FORMAT_UINT8, curtain_s2_p1_vlist, 3, NULL, 0, NULL, 0.0, -1 },
        { 2, 2, "urn:gb-t-46456:property:motor-control:0000396e:gb:electric-curtain:1", "Motor control", 8, GB_FORMAT_UINT8, curtain_s2_p2_vlist, 6, NULL, 0, NULL, 0.0, -1 },
        { 3, 2, "urn:gb-t-46456:property:curtain-speed:0000396f:gb:electric-curtain:1", "Speed level", 7, GB_FORMAT_UINT8, curtain_s2_p3_vlist, 3, NULL, 0, NULL, 0.0, -1 },
        { 4, 2, "urn:gb-t-46456:property:curtain-speed-value:00003970:gb:electric-curtain:1", "Stepless speed control", 7, GB_FORMAT_UINT8, NULL, 0, curtain_s2_p4_range, 3, "%", 0.0, -1 },
        { 5, 2, "urn:gb-t-46456:property:motor-reverse:00003971:gb:electric-curtain:1", "Motor reverse", 7, GB_FORMAT_BOOL, curtain_s2_p5_vlist, 2, NULL, 0, NULL, 0.0, -1 },
        { 6, 2, "urn:gb-t-46456:property:manual-mode:00003972:gb:electric-curtain:1", "Pull-to-start", 7, GB_FORMAT_BOOL, curtain_s2_p6_vlist, 2, NULL, 0, NULL, 0.0, -1 },
        { 7, 2, "urn:gb-t-46456:property:current-position:00003973:gb:electric-curtain:1", "Current position<br>(Note: 0 means fully closed,<br>100 means fully open)", 5, GB_FORMAT_UINT8, NULL, 0, curtain_s2_p7_range, 3, "%", 0.0, -1 },
        { 8, 2, "urn:gb-t-46456:property:target-position:00003974:gb:electric-curtain:1", "Set position<br>(Note: 0 means fully closed, <br>100 means fully open)", 7, GB_FORMAT_UINT8, NULL, 0, curtain_s2_p8_range, 3, "%", 0.0, -1 },
        { 9, 2, "urn:gb-t-46456:property:jog-direction:00003977:gb:electric-curtain:1", "Jog direction", 8, GB_FORMAT_UINT8, curtain_s2_p9_vlist, 2, NULL, 0, NULL, 0.0, -1 },
        { 10, 2, "urn:gb-t-46456:property:travel-time:00003975:gb:electric-curtain:1", "Total run time", 5, GB_FORMAT_UINT16, NULL, 0, curtain_s2_p10_range, 3, "s", 0.0, -1 },
        { 11, 2, "urn:gb-t-46456:property:angle:00003976:gb:electric-curtain:1", "Dimming angle", 7, GB_FORMAT_UINT8, NULL, 0, curtain_s2_p11_range, 3, "deg", 0.0, -1 }
    };
    static const gb_argument_def curtain_s2_a1_in[] = {
        { "urn:gb-t-46456:property:motor-control:0000396e:gb:electric-curtain:1" },
    };
    static const gb_argument_def curtain_s2_a4_in[] = {
        { "urn:gb-t-46456:property:jog-direction:00003977:gb:electric-curtain:1" },
    };
    static const gb_action_def s2_actions[] = {
        { 1, 2, "urn:gb-t-46456:action:curtain-control:0000396d:gb:electric-curtain:1", "Open/close control", curtain_s2_a1_in, 1, NULL, 0 },
        { 2, 2, "urn:gb-t-46456:action:clear-travel:0000396e:gb:electric-curtain:1", "Clear route", NULL, 0, NULL, 0 },
        { 3, 2, "urn:gb-t-46456:action:adjust-travel:0000396f:gb:electric-curtain:1", "Calibration stroke", NULL, 0, NULL, 0 },
        { 4, 2, "urn:gb-t-46456:action:jog-control:00003970:gb:electric-curtain:1", "Jog control", curtain_s2_a4_in, 1, NULL, 0 }
    };
    static const gb_property_def s3_props[] = {
        { 1, 3, "urn:gb-t-46456:property:err-list:00003978:gb:electric-curtain:1", "Fault list", 5, GB_FORMAT_BITMASK16, curtain_s3_p1_vlist, 1, NULL, 0, NULL, 0.0, -1 }
    };
    static const gb_event_def s3_events[] = {
        { 1, 3, "urn:gb-t-46456:event:overheat-protection:0000396e:gb:electric-curtain:1", "Overtemperature protection", NULL, 0 }
    };
    static const gb_service_def services[] = {
        { 1, "urn:gb-t-46456:service:device-info:00000000:gb:electric-curtain:1", "Product information", s1_props, 1, NULL, 0, NULL, 0 },
        { 2, "urn:gb-t-46456:service:curtain:00000700:gb:electric-curtain:1", "Curtain", s2_props, 11, s2_actions, 4, NULL, 0 },
        { 3, "urn:gb-t-46456:service:fault-alert:00000703:gb:electric-curtain:1", "Faults and alerts", s3_props, 1, NULL, 0, s3_events, 1 }
    };
    static const gb_model_def model = { "urn:gb-t-46456:device:electric-curtain:00003830:gb:electric-curtain:1", "Electric Curtain", services, sizeof(services) / sizeof(services[0]) };
    return &model;
}

