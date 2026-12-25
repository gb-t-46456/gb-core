/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_PRODUCT_OBSERVER_EVENT_OBSERVER_H
#define GB_MODEL_IOT_TYPEDEF_PRODUCT_OBSERVER_EVENT_OBSERVER_H

#include <gbcore/model/operation/gb_event_operation.h>
#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef void (*GbEventObserver)(GbEventOperation *event, void *product);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_PRODUCT_OBSERVER_EVENT_OBSERVER_H */
