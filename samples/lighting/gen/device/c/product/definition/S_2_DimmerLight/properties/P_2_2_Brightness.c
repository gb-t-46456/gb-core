#include "P_2_2_Brightness.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_2_Brightness(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_2_Brightness, "gb-t-46456", "brightness", 0x0000006F, NULL, GB_MODEL_FORMAT_UINT8, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:brightness:0000006f:gb:dimming-lighting:1");
        GbProperty_SetDescription(thiz, "Lighting brightness");

        GbProperty_SetUnit(thiz, "%");

        {
            GbJsonValue *min = GbJsonValue_NewInteger(1);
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
