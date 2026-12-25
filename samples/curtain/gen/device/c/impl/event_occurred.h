#ifndef __EVENT_OCCURRED_H__
#define __EVENT_OCCURRED_H__

#include <gbcore/base/gb_base.h>
#include <gbcore/model/product/gb_product.h>

GB_BEGIN_DECLS


// 事件：Faults and alerts.Overtemperature protection
GbRet event_3_1_overheat_protection(
    GbProduct *product
);

GB_END_DECLS

#endif /* __EVENT_OCCURRED_H__ */
