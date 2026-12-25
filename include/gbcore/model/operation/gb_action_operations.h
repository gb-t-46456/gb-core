/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_OPERATION_ACTION_OPERATIONS_H
#define GB_MODEL_IOT_TYPEDEF_OPERATION_ACTION_OPERATIONS_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/device/gb_action_id.h>

GB_BEGIN_DECLS

typedef struct
{
    GbList        actions;  /* GbActionOperation* */
} GbActionOperations;

GB_MODEL_API
GbActionOperations * GbActionOperations_New(void);

GB_MODEL_API
void GbActionOperations_Delete(GbActionOperations *thiz);

GB_MODEL_API
GbRet GbActionOperations_Construct(GbActionOperations *thiz);

GB_MODEL_API
void GbActionOperations_Dispose(GbActionOperations *thiz);

GB_MODEL_API
GbRet GbActionOperations_Copy(GbActionOperations *dst, GbActionOperations *src);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_OPERATION_ACTION_OPERATIONS_H */