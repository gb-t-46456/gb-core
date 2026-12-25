#include "P_2_4_LightOffGradientTime.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_4_LightOffGradientTime(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_4_LightOffGradientTime, "gb-t-46456", "light-off-gradient-time", 0x00004A3B, NULL, GB_MODEL_FORMAT_SCALED16, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:light-off-gradient-time:00004a3b:gb:dimming-lighting:1");
        GbProperty_SetDescription(thiz, "Light fade-out duration");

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
