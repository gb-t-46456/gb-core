#include "P_2_10_TravelTime.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_10_TravelTime(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_10_TravelTime, "gb-t-46456", "travel-time", 0x00003975, NULL, GB_MODEL_FORMAT_UINT16, GB_ACCESS_RN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:travel-time:00003975:gb:electric-curtain:1");
        GbProperty_SetDescription(thiz, "Total run time");

        GbProperty_SetUnit(thiz, "s");

        {
            GbJsonValue *min = GbJsonValue_NewInteger(0);
            GbJsonValue *max = GbJsonValue_NewInteger(480);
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
