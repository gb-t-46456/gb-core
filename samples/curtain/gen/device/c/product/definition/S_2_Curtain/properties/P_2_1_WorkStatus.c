#include "P_2_1_WorkStatus.h"
#include "product/iid/IID.h"
#include <tinycore/json_value.h>
#include <tinyspec/typedef/device/property/constraint/value_range.h>
#include <tinyspec/typedef/device/property/constraint/value_list.h>

Property * P_2_1_WorkStatus(void)
{
    Property *thiz = NULL;

    do
    {
        thiz = Property_NewInstance(IID_2_1_WorkStatus, "gb-t-46456", "work-status", 0x0000396D, NULL, FORMAT_UINT8, ACCESS_RN, NULL);
        if (thiz == NULL)
        {
            break;
        }

        thiz->valueList = ValueList_New();
        if (thiz->valueList == NULL)
        {
            Property_Delete(thiz);
            thiz = NULL;
            break;
        }

        {
            JsonValue *value = JsonValue_NewInteger(0);

            /* ValueList_Put 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || RET_FAILED(ValueList_Put(thiz->valueList, value)))
            {
                JsonValue_Delete(value);
                Property_Delete(thiz);
                thiz = NULL;
                break;
            }

            JsonValue_Delete(value);
        }

        {
            JsonValue *value = JsonValue_NewInteger(1);

            /* ValueList_Put 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || RET_FAILED(ValueList_Put(thiz->valueList, value)))
            {
                JsonValue_Delete(value);
                Property_Delete(thiz);
                thiz = NULL;
                break;
            }

            JsonValue_Delete(value);
        }

        {
            JsonValue *value = JsonValue_NewInteger(2);

            /* ValueList_Put 深拷贝入参；原值由本函数负责释放 */
            if (value == NULL || RET_FAILED(ValueList_Put(thiz->valueList, value)))
            {
                JsonValue_Delete(value);
                Property_Delete(thiz);
                thiz = NULL;
                break;
            }

            JsonValue_Delete(value);
        }

    } while (false);

    return thiz;
}
