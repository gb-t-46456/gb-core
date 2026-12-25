#include "P_3_1_ErrList.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_3_1_ErrList(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_3_1_ErrList, "gb-t-46456", "err-list", 0x00004A46, NULL, GB_MODEL_FORMAT_BITMASK16, GB_ACCESS_RN, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:err-list:00004a46:gb:dimming-lighting:1");
        GbProperty_SetDescription(thiz, "Fault list");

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
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Overvoltage", true, 0u)))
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
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Overcurrent", true, 1u)))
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
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Undervoltage", true, 2u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(3);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Undercurrent", true, 3u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(4);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Overload", true, 4u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(5);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Light source open circuit", true, 5u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(6);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Light source short circuit", true, 6u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(7);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Overtemperature", true, 7u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(8);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Internal communication fault", true, 8u)))
            {
                GbJsonValue_Delete(value);
                GbProperty_Delete(thiz);
                thiz = NULL;
                break;
            }

            GbJsonValue_Delete(value);
        }

        {
            GbJsonValue *value = GbJsonValue_NewInteger(15);

            /* GbValueList_PutEx 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || GB_RET_FAILED(GbValueList_PutEx(thiz->valueList, value, "Other fault", true, 15u)))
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
