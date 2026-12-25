#include "P_2_8_TargetPosition.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_8_TargetPosition(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_8_TargetPosition, "gb-t-46456", "target-position", 0x00003974, NULL, GB_MODEL_FORMAT_UINT8, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:target-position:00003974:gb:electric-curtain:1");
        GbProperty_SetDescription(thiz, "Set position<br>(Note: 0 means fully closed, <br>100 means fully open)");

        GbProperty_SetUnit(thiz, "%");

        {
            GbJsonValue *min = GbJsonValue_NewInteger(0);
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
