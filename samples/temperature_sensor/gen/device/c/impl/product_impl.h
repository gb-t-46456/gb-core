#ifndef __PRODUCT_IMPL_H__
#define __PRODUCT_IMPL_H__

#include <tinycore/tiny_typedef.h>
#include "action_results.h"

TINY_BEGIN_DECLS

// 读：Product information.Firmware version
const char * get_1_1_FirmVersion(void);
// 读：Environmental parameters.Current temperature
int16_t get_2_3_CurrentTemperature(void);
// 读：Environmental parameters.Current humidity
uint16_t get_2_4_CurrentHumidity(void);
// 读：Product display unit.Temperature display unit
uint8_t get_3_1_TemperatureUnit(void);
// 写：Product display unit.Temperature display unit
void set_3_1_TemperatureUnit(uint8_t value);
// 读：Battery.Battery level
uint8_t get_4_2_Battery(void);

TINY_END_DECLS

#endif /* __PRODUCT_IMPL_H__ */
