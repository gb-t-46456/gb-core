#ifndef __PRODUCT_IMPL_H__
#define __PRODUCT_IMPL_H__

#include <tinycore/tiny_typedef.h>
#include "action_results.h"

TINY_BEGIN_DECLS

// 读：Product information.Firmware version
const char * get_1_1_FirmVersion(void);
// 读：Curtain.Work status
uint8_t get_2_1_WorkStatus(void);
// 读：Curtain.Speed level
uint8_t get_2_3_CurtainSpeed(void);
// 写：Curtain.Speed level
void set_2_3_CurtainSpeed(uint8_t value);
// 读：Curtain.Stepless speed control
uint8_t get_2_4_CurtainSpeedValue(void);
// 写：Curtain.Stepless speed control
void set_2_4_CurtainSpeedValue(uint8_t value);
// 读：Curtain.Motor reverse
bool get_2_5_MotorReverse(void);
// 写：Curtain.Motor reverse
void set_2_5_MotorReverse(bool value);
// 读：Curtain.Pull-to-start
bool get_2_6_ManualMode(void);
// 写：Curtain.Pull-to-start
void set_2_6_ManualMode(bool value);
// 读：Curtain.Current position<br>(Note: 0 means fully closed,<br>100 means fully open)
uint8_t get_2_7_CurrentPosition(void);
// 读：Curtain.Set position<br>(Note: 0 means fully closed, <br>100 means fully open)
uint8_t get_2_8_TargetPosition(void);
// 写：Curtain.Set position<br>(Note: 0 means fully closed, <br>100 means fully open)
void set_2_8_TargetPosition(uint8_t value);
// 读：Curtain.Total run time
uint16_t get_2_10_TravelTime(void);
// 读：Curtain.Dimming angle
uint8_t get_2_11_Angle(void);
// 写：Curtain.Dimming angle
void set_2_11_Angle(uint8_t value);
// 动作：Curtain.Open/close control
void invoke_2_1_CurtainControl(const uint8_t *motor_control);
// 动作：Curtain.Clear route
void invoke_2_2_ClearTravel(void);
// 动作：Curtain.Calibration stroke
void invoke_2_3_AdjustTravel(void);
// 动作：Curtain.Jog control
void invoke_2_4_JogControl(const uint8_t *jog_direction);
// 读：Faults and alerts.Fault list
uint16_t get_3_1_ErrList(void);

TINY_END_DECLS

#endif /* __PRODUCT_IMPL_H__ */
