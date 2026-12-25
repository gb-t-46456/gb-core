#ifndef __PRODUCT_IMPL_H__
#define __PRODUCT_IMPL_H__

#include <tinycore/tiny_typedef.h>
#include "action_results.h"

TINY_BEGIN_DECLS

// 读：Product information.Firmware version
const char * get_1_1_FirmVersion(void);
// 读：On-off.On-off
bool get_2_1_On(void);
// 写：On-off.On-off
void set_2_1_On(bool value);
// 动作：On-off.On-off state toggle
void invoke_2_1_Toggle(void);
// 读：Smart socket.Default power-on state
uint8_t get_3_1_DefaultPowerOnStatus(void);
// 写：Smart socket.Default power-on state
void set_3_1_DefaultPowerOnStatus(uint8_t value);
// 读：Smart socket.Alarm type
uint8_t get_3_2_AlarmType(void);
// 读：Indicator light.Indicator light switch
bool get_4_1_IndicatorLightOnOff(void);
// 写：Indicator light.Indicator light switch
void set_4_1_IndicatorLightOnOff(bool value);
// 读：Energy statistics.Current power
uint16_t get_5_1_CurrentPower(void);
// 读：Child lock.Child lock
bool get_6_1_ChildLockStatus(void);
// 写：Child lock.Child lock
void set_6_1_ChildLockStatus(bool value);

TINY_END_DECLS

#endif /* __PRODUCT_IMPL_H__ */
