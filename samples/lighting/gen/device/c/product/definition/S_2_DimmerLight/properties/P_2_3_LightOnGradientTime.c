#include "P_2_3_LightOnGradientTime.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_3_LightOnGradientTime(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_3_LightOnGradientTime, "gb-t-46456", "light-on-gradient-time", 0x00004A3A, NULL, GB_MODEL_FORMAT_SCALED16, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:light-on-gradient-time:00004a3a:gb:dimming-lighting:1");
        GbProperty_SetDescription(thiz, "Light-on fade-in duration");

        GbProperty_SetScale(thiz, 0.1);

        GbProperty_SetUnit(thiz, "s");

        {
            GbJsonValue *min = GbJsonValue_NewInteger(0);
            GbJsonValue *max = GbJsonValue_NewInteger(60000);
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
