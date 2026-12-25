/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_PRODUCT_HANDLER_ACTION_HANDLER_H
#define GB_MODEL_IOT_TYPEDEF_PRODUCT_HANDLER_ACTION_HANDLER_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/operation/gb_action_operation.h>

GB_BEGIN_DECLS

typedef void (*GbActionOnInvoke)(GbActionOperation *operation, void *product);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_PRODUCT_HANDLER_ACTION_HANDLER_H */
