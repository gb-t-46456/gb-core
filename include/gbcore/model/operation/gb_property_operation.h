/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_OPERATION_PROPERTY_OPERATION_H
#define GB_MODEL_IOT_TYPEDEF_OPERATION_PROPERTY_OPERATION_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_property_id.h>

GB_BEGIN_DECLS

typedef struct
{
    GbPropertyId      pid;
    GbJsonValue     * value;
    int             status;
    bool            argumentsCompact;  /* 组合值解码自紧凑形态（"#iid" 键） */
    char            description[GB_MODEL_DESCRIPTION_LENGTH];
} GbPropertyOperation;

GB_MODEL_API
GbPropertyOperation * GbPropertyOperation_New(void);

GB_MODEL_API
GbPropertyOperation * GbPropertyOperation_NewFrom(const char *did, uint16_t siid, uint16_t piid);

GB_MODEL_API
GbPropertyOperation * GbPropertyOperation_NewValue(const char *did, uint16_t siid, uint16_t piid, GbJsonValue *value);

/** 从 wire 值解码：组合值会递归规范化为裸 iid 键对象，并记录是否紧凑形态。 */
GB_MODEL_API
GbRet GbPropertyOperation_SetWireValue(GbPropertyOperation *thiz, const GbJsonValue *wire);

/** 把当前值编码为 wire 形态（组合值按 argumentsCompact 输出），调用方持有。 */
GB_MODEL_API
GbJsonValue * GbPropertyOperation_NewWireValue(const GbPropertyOperation *thiz);

GB_MODEL_API
GbPropertyOperation * GbPropertyOperation_CopyFrom(GbPropertyOperation *other);

GB_MODEL_API
GbRet GbPropertyOperation_Copy(GbPropertyOperation *thiz, GbPropertyOperation *other);

GB_MODEL_API
void GbPropertyOperation_Delete(GbPropertyOperation *thiz);

GB_MODEL_API
GbRet GbPropertyOperation_Construct(GbPropertyOperation *thiz);

GB_MODEL_API
void GbPropertyOperation_Dispose(GbPropertyOperation *thiz);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_OPERATION_PROPERTY_OPERATION_H */
