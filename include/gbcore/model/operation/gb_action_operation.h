/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_OPERATION_ACTION_OPERATION_H
#define GB_MODEL_IOT_TYPEDEF_OPERATION_ACTION_OPERATION_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/operation/gb_argument_operation.h>
#include <gbcore/model/device/gb_action_id.h>

GB_BEGIN_DECLS

typedef struct
{
    GbActionId            aid;
    int                 status;
    GbList            in;                     /* GbArgumentOperation* */
    GbList            out;                    /* GbArgumentOperation* */
    bool                argumentsCompact;
} GbActionOperation;

GB_MODEL_API
GbActionOperation * GbActionOperation_New(void);

GB_MODEL_API
void GbActionOperation_Delete(GbActionOperation *thiz);

GB_MODEL_API
GbRet GbActionOperation_Construct(GbActionOperation *thiz);

GB_MODEL_API
void GbActionOperation_Dispose(GbActionOperation *thiz);

GB_MODEL_API
GbRet GbActionOperation_Copy(GbActionOperation *dst, GbActionOperation *src);

/** 按 piid 查入参/出参运行值，不存在返回 NULL。 */
GB_MODEL_API
GbArgumentOperation * GbActionOperation_GetIn(GbActionOperation *thiz, uint16_t piid);

GB_MODEL_API
GbArgumentOperation * GbActionOperation_GetOut(GbActionOperation *thiz, uint16_t piid);

/** 按 piid 查入参/出参运行值，不存在则创建一个空参数并加入列表。 */
GB_MODEL_API
GbArgumentOperation * GbActionOperation_EnsureIn(GbActionOperation *thiz, uint16_t piid);

GB_MODEL_API
GbArgumentOperation * GbActionOperation_EnsureOut(GbActionOperation *thiz, uint16_t piid);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_OPERATION_ACTION_OPERATION_H */
