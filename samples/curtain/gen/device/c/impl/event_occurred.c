/*
 * event_occurred.c — 事件通知封装
 *
 * 由应用层调用，构造事件参数并交给 GbProduct_NotifyEventOccurred 发送
 * 一条 message/event-occurred 通知。
 */
#include "event_occurred.h"

#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_value.h>

#include "product/iid/IID.h"

/*
 * 向目标 GbProduct 发送 Faults and alerts.Overtemperature protection 事件（IID_3_FaultAlert / eiid=1）。
 * 参数按事件定义组装为 wire 格式：
 *   arguments: []
 */
GbRet event_3_1_overheat_protection(
    GbProduct *product
)
{
    GbJsonArray *args = NULL;
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(product, GB_BASE_RET_E_NULL_PTR);

    do
    {
        args = GbJsonArray_New();
        if (args == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        GbProduct_NotifyEventOccurred(product, IID_3_FaultAlert, IID_3_1_OverheatProtection, args);
    } while (false);

    GbJsonArray_Delete(args);

    return ret;
}

