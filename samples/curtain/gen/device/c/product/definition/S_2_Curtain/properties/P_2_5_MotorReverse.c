#include "P_2_5_MotorReverse.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_5_MotorReverse(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_5_MotorReverse, "gb-t-46456", "motor-reverse", 0x00003971, NULL, GB_MODEL_FORMAT_BOOL, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:motor-reverse:00003971:gb:electric-curtain:1");
        GbProperty_SetDescription(thiz, "Motor reverse");

        thiz->valueList = GbValueList_New();
        if (thiz->valueList == NULL)
        {
            GbProperty_Delete(thiz);
            thiz = NULL;
            break;
        }

        {
            GbJsonValue *value = GbJsonValue_NewBoolean(false);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Off", false, 0u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewBoolean(true);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "On", false, 0u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

    } while (false);

    return thiz;
}
