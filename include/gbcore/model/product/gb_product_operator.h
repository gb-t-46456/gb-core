/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_PRODUCT_OPERATOR_PRODUCT_OPERATOR_H
#define GB_MODEL_IOT_TYPEDEF_PRODUCT_OPERATOR_PRODUCT_OPERATOR_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/operation/gb_property_operations.h>
#include <gbcore/model/operation/gb_action_operations.h>

GB_BEGIN_DECLS

GB_MODEL_API
GbPropertyOperations * GbProduct_GetAllProperties(GbProduct *thiz);

GB_MODEL_API
void GbProduct_TryReadProperties(GbProduct *thiz, GbPropertyOperations *operations);

GB_MODEL_API
void GbProduct_TryWriteProperties(GbProduct *thiz, GbPropertyOperations *operations);

GB_MODEL_API
void GbProduct_TryInvokeAction(GbProduct *thiz, GbActionOperation *operation);

GB_MODEL_API
void GbProduct_TryInvokeActions(GbProduct *thiz, GbActionOperations *operations);

GB_MODEL_API
GbRet GbProduct_TryChangePropertyValue(GbProduct *thiz, GbPropertyOperation *o, bool save);

GB_MODEL_API
GbRet GbProduct_TryProduceEvent(GbProduct *thiz, GbEventOperation *o);

GB_MODEL_API
GbRet GbProduct_DoChangePropertyValue(GbProduct *thiz, GbPropertyOperation *o);

GB_MODEL_API
GbPropertyOperations * GbProduct_GetChangedProperties(GbProduct *thiz);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_PRODUCT_OPERATOR_PRODUCT_OPERATOR_H */
