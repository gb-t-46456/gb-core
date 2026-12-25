/*
 * event_occurred.c — 事件通知封装
 *
 * 由应用层调用，构造事件参数并交给 Product_NotifyEventOccurred 发送
 * 一条 message/event-occurred 通知。
 */
#include "event_occurred.h"

#include <tinycore/json_array.h>
#include <tinycore/json_object.h>
#include <tinycore/json_value.h>

#include "product/iid/IID.h"

/*
 * 向目标 Product 发送 Faults and alerts.Overtemperature protection 事件（IID_3_FaultAlert / eiid=1）。
 * 参数按事件定义组装为 wire 格式：
 *   arguments: []
 */
TinyRet event_3_1_overheat_protection(
    Product *product
)
{
    JsonArray *args = NULL;
    TinyRet ret = TINY_RET_OK;

    RETURN_VAL_IF_FAIL(product, TINY_RET_E_NULL_PTR);

    do
    {
        args = JsonArray_New();
        if (args == NULL)
        {
            ret = TINY_RET_E_NO_MEMORY;
            break;
        }

        Product_NotifyEventOccurred(product, IID_3_FaultAlert, IID_3_1_OverheatProtection, args);
    } while (false);

    JsonArray_Delete(args);

    return ret;
}

