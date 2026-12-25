/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_OPERATION_PROPERTY_OPERATIONS_H
#define GB_MODEL_IOT_TYPEDEF_OPERATION_PROPERTY_OPERATIONS_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/device/gb_property_id.h>

GB_BEGIN_DECLS

typedef struct
{
    GbList        properties;
} GbPropertyOperations;

GB_MODEL_API
GbPropertyOperations * GbPropertyOperations_New(void);

GB_MODEL_API
void GbPropertyOperations_Delete(GbPropertyOperations *thiz);

GB_MODEL_API
GbRet GbPropertyOperations_Construct(GbPropertyOperations *thiz);

GB_MODEL_API
void GbPropertyOperations_Dispose(GbPropertyOperations *thiz);

GB_MODEL_API
GbRet GbPropertyOperations_Copy(GbPropertyOperations *dst, GbPropertyOperations *src);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_OPERATION_PROPERTY_OPERATIONS_H */
