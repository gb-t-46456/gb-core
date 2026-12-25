#include "P_6_1_ChildLockStatus.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_6_1_ChildLockStatus(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_6_1_ChildLockStatus, "gb-t-46456", "child-lock-status", 0x00000067, NULL, GB_MODEL_FORMAT_BOOL, GB_ACCESS_RWN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:child-lock-status:00000067:gb:smart-socket:1");
        GbProperty_SetDescription(thiz, "Child lock");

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
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Unlock", false, 0u)))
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
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Lock", false, 0u)))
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
