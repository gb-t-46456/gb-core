#ifndef __EVENT_OCCURRED_H__
#define __EVENT_OCCURRED_H__

#include <tinycore/tiny_typedef.h>
#include <tinyspec/typedef/product/product.h>

TINY_BEGIN_DECLS


// 事件：Faults and alerts.Overtemperature protection
TinyRet event_3_1_overheat_protection(
    Product *product
);

TINY_END_DECLS

#endif /* __EVENT_OCCURRED_H__ */
