#include "P_2_6_DefaultPowerOnStatus.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_6_DefaultPowerOnStatus(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_6_DefaultPowerOnStatus, "gb-t-46456", "default-power-on-status", 0x00004A42, NULL, GB_MODEL_FORMAT_UINT8, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:default-power-on-status:00004a42:gb:dimming-lighting:1");
        GbProperty_SetDescription(thiz, "Default power-on state");

        thiz->valueList = GbValueList_New();
        if (thiz->valueList == NULL)
        {
            GbProperty_Delete(thiz);
            thiz = NULL;
            break;
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(0);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Off at power-on", false, 0u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(1);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "On at power-on", false, 0u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(2);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Power-off memory", false, 0u)))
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
