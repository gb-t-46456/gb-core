#include "P_2_9_JogDirection.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_2_9_JogDirection(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_2_9_JogDirection, "gb-t-46456", "jog-direction", 0x00003977, NULL, GB_MODEL_FORMAT_UINT8, GB_ACCESS_ARGUMENT, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:jog-direction:00003977:gb:electric-curtain:1");
        GbProperty_SetDescription(thiz, "Jog direction");

        thiz->valueList = GbValueList_New();
        if (thiz->valueList == NULL)
        {
            GbProperty_Delete(thiz);
            thiz = NULL;
            break;
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(1);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Up", false, 0u)))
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
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Down", false, 0u)))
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
