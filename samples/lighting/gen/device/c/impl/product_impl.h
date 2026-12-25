#ifndef __PRODUCT_IMPL_H__
#define __PRODUCT_IMPL_H__

#include <tinycore/tiny_typedef.h>
#include "action_results.h"

TINY_BEGIN_DECLS

// 读：Product information.Firmware version
const char * get_1_1_FirmVersion(void);
// 读：Dimmable light.Lighting switch
bool get_2_1_LightOnOff(void);
// 写：Dimmable light.Lighting switch
void set_2_1_LightOnOff(bool value);
// 读：Dimmable light.Lighting brightness
uint8_t get_2_2_Brightness(void);
// 写：Dimmable light.Lighting brightness
void set_2_2_Brightness(uint8_t value);
// 读：Dimmable light.Light-on fade-in duration
uint16_t get_2_3_LightOnGradientTime(void);
// 写：Dimmable light.Light-on fade-in duration
void set_2_3_LightOnGradientTime(uint16_t value);
// 读：Dimmable light.Light fade-out duration
uint16_t get_2_4_LightOffGradientTime(void);
// 写：Dimmable light.Light fade-out duration
void set_2_4_LightOffGradientTime(uint16_t value);
// 读：Dimmable light.Fade duration
uint16_t get_2_5_TransTime(void);
// 写：Dimmable light.Fade duration
void set_2_5_TransTime(uint16_t value);
// 读：Dimmable light.Default power-on state
uint8_t get_2_6_DefaultPowerOnStatus(void);
// 写：Dimmable light.Default power-on state
void set_2_6_DefaultPowerOnStatus(uint8_t value);
// 读：Dimmable light.Wall switch toggle mode enable
bool get_2_7_WallSwitchEnabled(void);
// 写：Dimmable light.Wall switch toggle mode enable
void set_2_7_WallSwitchEnabled(bool value);
// 动作：Dimmable light.On-off state toggle
void invoke_2_1_Toggle(void);
// 动作：Dimmable light.Device identification
void invoke_2_2_DevIdentify(void);
// 读：Faults and alerts.Fault list
uint16_t get_3_1_ErrList(void);

TINY_END_DECLS

#endif /* __PRODUCT_IMPL_H__ */
