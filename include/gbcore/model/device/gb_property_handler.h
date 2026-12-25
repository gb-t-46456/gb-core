/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_PRODUCT_HANDLER_PROPERTY_HANDLER_H
#define GB_MODEL_IOT_TYPEDEF_PRODUCT_HANDLER_PROPERTY_HANDLER_H

#include <gbcore/model/operation/gb_property_operation.h>
#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef void (*GbPropertyOnGet)(GbPropertyOperation *operation, void *product);
typedef void (*GbPropertyOnSet)(GbPropertyOperation *operation, void *product);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_PRODUCT_HANDLER_PROPERTY_HANDLER_H */
