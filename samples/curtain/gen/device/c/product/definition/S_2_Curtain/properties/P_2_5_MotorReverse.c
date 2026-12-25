#include "P_2_5_MotorReverse.h"
#include "product/iid/IID.h"
#include <tinycore/json_value.h>
#include <tinyspec/typedef/device/property/constraint/value_range.h>
#include <tinyspec/typedef/device/property/constraint/value_list.h>

Property * P_2_5_MotorReverse(void)
{
    Property *thiz = NULL;

    do
    {
        thiz = Property_NewInstance(IID_2_5_MotorReverse, "gb-t-46456", "motor-reverse", 0x00003971, NULL, FORMAT_BOOL, ACCESS_RWN, NULL);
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
            JsonValue *value = JsonValue_NewBoolean(false);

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
            JsonValue *value = JsonValue_NewBoolean(true);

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
