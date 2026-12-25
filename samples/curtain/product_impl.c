/* Handwritten device behavior for the generated electric curtain contract. */
#include "gb_sample.h"

#include "gbcore/stack/device/gb_device.h"
#include "gbcore/stack/platform/gb_platform.h"
#include "impl/event_occurred.h"
#include "impl/product_impl.h"

#include <stdio.h>

static gb_device *g_device;
static int g_position;          /* 0 closed .. 100 open */
static int g_target;
static int g_work_status;       /* 0 pause, 1 opening, 2 closing */
static uint8_t g_curtain_speed;
static uint8_t g_curtain_speed_value;
static bool g_motor_reverse;
static bool g_manual_mode;
static uint16_t g_travel_time;
static uint8_t g_angle;
static uint16_t g_err_list;
static uint64_t g_motor_start_ms;
static uint64_t g_last_step_ms;
static int g_position_step_acc; /* fractional position accumulator (1/1000 %) */
static bool g_overheat_reported;

static void notify_property(uint8_t service_iid, uint8_t property_iid)
{
    if (g_device) {
        (void)gb_device_notify_property(g_device, service_iid, property_iid);
    }
}

static void curtain_publish(void)
{
    notify_property(2, 1);
    notify_property(2, 7);
    notify_property(2, 8);
}

static void curtain_start(int status, uint64_t now_ms)
{
    if (g_work_status != status) {
        g_work_status = status;
        g_motor_start_ms = now_ms;
        g_last_step_ms = now_ms;
        g_position_step_acc = 0;
    }
    if (status == 1) g_target = 100;
    else if (status == 2) g_target = 0;
    curtain_publish();
}

const char *get_1_1_FirmVersion(void) { return "1.0.0"; }

uint8_t get_2_1_WorkStatus(void) { return (uint8_t)g_work_status; }

uint8_t get_2_3_CurtainSpeed(void) { return g_curtain_speed; }
void set_2_3_CurtainSpeed(uint8_t value) { g_curtain_speed = value; }

uint8_t get_2_4_CurtainSpeedValue(void) { return g_curtain_speed_value; }
void set_2_4_CurtainSpeedValue(uint8_t value) { g_curtain_speed_value = value; }

bool get_2_5_MotorReverse(void) { return g_motor_reverse; }
void set_2_5_MotorReverse(bool value) { g_motor_reverse = value; }

bool get_2_6_ManualMode(void) { return g_manual_mode; }
void set_2_6_ManualMode(bool value) { g_manual_mode = value; }

uint8_t get_2_7_CurrentPosition(void) { return (uint8_t)g_position; }

uint8_t get_2_8_TargetPosition(void) { return (uint8_t)g_target; }
void set_2_8_TargetPosition(uint8_t value) { g_target = value; }

uint16_t get_2_10_TravelTime(void) { return g_travel_time; }

uint8_t get_2_11_Angle(void) { return g_angle; }
void set_2_11_Angle(uint8_t value) { g_angle = value; }

void invoke_2_1_CurtainControl(const uint8_t *motor_control)
{
    uint8_t control = motor_control ? *motor_control : 0;
    uint64_t now_ms = gb_platform_monotonic_ms();

    switch (control) {
    case 0: /* pause */
    case 5: /* shut down */
        g_work_status = 0;
        curtain_publish();
        break;
    case 1: /* open */
        curtain_start(1, now_ms);
        break;
    case 2: /* close */
        curtain_start(2, now_ms);
        break;
    case 3: /* open/stop, close/stop toggle */
    case 4: /* start/stop toggle */
        if (g_work_status != 0) {
            g_work_status = 0;
            curtain_publish();
        } else {
            curtain_start(g_position < 50 ? 1 : 2, now_ms);
        }
        break;
    default:
        break;
    }
}

void invoke_2_2_ClearTravel(void)
{
    g_work_status = 0;
    g_position = 0;
    g_target = 0;
    g_position_step_acc = 0;
    g_travel_time = 0;
    notify_property(2, 10);
    curtain_publish();
}

void invoke_2_3_AdjustTravel(void)
{
    g_work_status = 0;
    g_position = 0;
    g_target = 0;
    g_position_step_acc = 0;
    g_travel_time = 30;
    notify_property(2, 10);
    curtain_publish();
}

void invoke_2_4_JogControl(const uint8_t *jog_direction)
{
    if (!jog_direction) return;
    uint8_t direction = *jog_direction;
    if (direction == 1 && g_position < 100) g_position += 5;
    else if (direction == 2 && g_position > 0) g_position -= 5;
    if (g_position > 100) g_position = 100;
    if (g_position < 0) g_position = 0;
    g_target = g_position;
    g_work_status = 0;
    curtain_publish();
}

uint16_t get_3_1_ErrList(void) { return g_err_list; }

void gb_sample_app_setup(gb_device *device, void *user);
void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms);

void gb_sample_app_setup(gb_device *device, void *user)
{
    (void)user;
    g_device = device;
    g_position = 0;
    g_target = 0;
    g_work_status = 0;
    g_curtain_speed = 2;
    g_curtain_speed_value = 50;
    g_motor_reverse = false;
    g_manual_mode = false;
    g_travel_time = 30;
    g_angle = 0;
    g_err_list = 0;
    g_motor_start_ms = 0;
    g_last_step_ms = 0;
    g_position_step_acc = 0;
    g_overheat_reported = false;
}

void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms)
{
    (void)user;
    if (g_work_status == 0) return;
    uint64_t elapsed = now_ms - g_last_step_ms;
    if (elapsed < 100) return;
    g_last_step_ms = now_ms;
    uint64_t travel_ms = 30000;
    if (g_travel_time >= 1) travel_ms = (uint64_t)g_travel_time * 1000u;
    if (travel_ms < 1000) travel_ms = 1000;
    /* Accumulate position change in thousandths of a percent. */
    uint64_t delta_ms = elapsed > 1000 ? 1000 : elapsed;
    int step = (int)((delta_ms * 100000u) / travel_ms);
    g_position_step_acc += step;
    int whole = g_position_step_acc / 1000;
    if (whole == 0) return;
    g_position_step_acc -= whole * 1000;
    int direction = g_work_status == 1 ? 1 : -1;
    int new_pos = g_position + direction * whole;
    bool arrived = false;
    if (new_pos >= g_target && direction > 0) { new_pos = g_target; arrived = true; }
    if (new_pos <= g_target && direction < 0) { new_pos = g_target; arrived = true; }
    if (new_pos > 100) new_pos = 100;
    if (new_pos < 0) new_pos = 0;
    if (new_pos != g_position) {
        g_position = new_pos;
        notify_property(2, 7);
    }
    if (arrived) {
        g_work_status = 0;
        notify_property(2, 1);
        printf("[curtain] reached position %d%%\n", g_position);
        fflush(stdout);
        return;
    }
    /* Overheat guard: stop if the motor runs continuously for 3x travel time + 60 s. */
    if (!g_overheat_reported && now_ms - g_motor_start_ms > travel_ms * 3 + 60000) {
        g_overheat_reported = true;
        g_work_status = 0;
        notify_property(2, 1);
        g_err_list = 1; /* err-list: motor stall */
        notify_property(3, 1);
        GbProduct *product = gb_device_product(device);
        if (product) (void)event_3_1_overheat_protection(product);
    }
    if (now_ms - g_motor_start_ms < travel_ms) g_overheat_reported = false;
}
