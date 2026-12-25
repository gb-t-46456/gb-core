#include "P_2_3_CurrentTemperature.h"
#include "product/iid/IID.h"
#include <tinycore/json_value.h>
#include <tinyspec/typedef/device/property/constraint/value_range.h>
#include <tinyspec/typedef/device/property/constraint/value_list.h>

Property * P_2_3_CurrentTemperature(void)
{
    Property *thiz = NULL;

    do
    {
        thiz = Property_NewInstance(IID_2_3_CurrentTemperature, "gb-t-46456", "current-temperature", 0x00000068, NULL, FORMAT_SCALED16, ACCESS_RN, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property_SetScale(thiz, 1.0);

        Property_SetUnit(thiz, "C");

        {
            JsonValue *min = JsonValue_NewInteger(-40);
            JsonValue *max = JsonValue_NewInteger(100);
            JsonValue *step = JsonValue_NewInteger(1);

            /* ValueRange_New 深拷贝入参；原值由本函数负责释放 */
            thiz->valueRange = ValueRange_New(min, max, step);
            JsonValue_Delete(min);
            JsonValue_Delete(max);
            JsonValue_Delete(step);

            if (thiz->valueRange == NULL)
            {
                Property_Delete(thiz);
                thiz = NULL;
                break;
            }
        }

    } while (false);

    return thiz;
}
