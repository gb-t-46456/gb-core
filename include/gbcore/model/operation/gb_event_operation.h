/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_OPERATION_EVENT_OPERATION_H
#define GB_MODEL_IOT_TYPEDEF_OPERATION_EVENT_OPERATION_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/operation/gb_argument_operation.h>
#include <gbcore/model/device/gb_event_id.h>

GB_BEGIN_DECLS

typedef struct
{
    GbEventId             eid;
    int                 status;
    GbList            arguments;      /* GbArgumentOperation* */
    bool                argumentsCompact;
} GbEventOperation;

GB_MODEL_API
GbEventOperation * GbEventOperation_New(void);

GB_MODEL_API
void GbEventOperation_Delete(GbEventOperation *thiz);

GB_MODEL_API
GbRet GbEventOperation_Construct(GbEventOperation *thiz);

GB_MODEL_API
void GbEventOperation_Dispose(GbEventOperation *thiz);

GB_MODEL_API
GbEventOperation * GbEventOperation_CopyFrom(GbEventOperation *other);

GB_MODEL_API
GbRet GbEventOperation_Copy(GbEventOperation *dst, GbEventOperation *src);

/** 按 piid 查参数运行值，不存在返回 NULL。 */
GB_MODEL_API
GbArgumentOperation * GbEventOperation_GetArgument(GbEventOperation *thiz, uint16_t piid);

/** 按 piid 查参数运行值，不存在则创建一个空参数并加入列表。 */
GB_MODEL_API
GbArgumentOperation * GbEventOperation_EnsureArgument(GbEventOperation *thiz, uint16_t piid);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_OPERATION_EVENT_OPERATION_H */
