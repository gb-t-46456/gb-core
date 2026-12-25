#include "P_2_3_CurrentTemperature.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_3_CurrentTemperature(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_3_CurrentTemperature, "gb-t-46456", "current-temperature", 0x00000068, NULL, GB_MODEL_FORMAT_SCALED16, GB_ACCESS_RN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:current-temperature:00000068:gb:temperature-humidity-sensor:1");
        GbProperty_SetDescription(thiz, "Current temperature");

        GbProperty_SetScale(thiz, 1.0);

        GbProperty_SetUnit(thiz, "C");

        {
            GbJsonValue *min = GbJsonValue_NewInteger(-40);
            GbJsonValue *max = GbJsonValue_NewInteger(100);
            GbJsonValue *step = GbJsonValue_NewInteger(1);

            /* ValueRange_New 深拷贝入参；原值由本函数负责释放 */
            thiz->valueRange = GbValueRange_New(min, max, step);
            GbJsonValue_Delete(min);
            GbJsonValue_Delete(max);
            GbJsonValue_Delete(step);

            if (thiz->valueRange == NULL)
            {
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }
        }

    } while (false);

    return thiz;
}
