/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_OPERATION_ARGUMENT_OPERATION_H
#define GB_MODEL_IOT_TYPEDEF_OPERATION_ARGUMENT_OPERATION_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/container/gb_list.h>

GB_BEGIN_DECLS

/**
 * 动作/事件的一个参数运行值（对齐 Java GbArgumentOperation）：
 * piid 标识参数定义，values 保存该参数的一个或多个值（repeat）。
 * 组合属性的每个 value 为裸 iid 键的 GB_JSON_OBJECT。
 */
typedef struct
{
    uint16_t            piid;
    GbJsonArray           values;
} GbArgumentOperation;

GB_MODEL_API
GbArgumentOperation * GbArgumentOperation_New(uint16_t piid);

GB_MODEL_API
void GbArgumentOperation_Delete(GbArgumentOperation *thiz);

GB_MODEL_API
GbRet GbArgumentOperation_Construct(GbArgumentOperation *thiz, uint16_t piid);

GB_MODEL_API
void GbArgumentOperation_Dispose(GbArgumentOperation *thiz);

GB_MODEL_API
GbRet GbArgumentOperation_Copy(GbArgumentOperation *dst, const GbArgumentOperation *src);

GB_MODEL_API
GbArgumentOperation * GbArgumentOperation_CopyFrom(const GbArgumentOperation *other);

/** 深拷贝一个值追加到 values。 */
GB_MODEL_API
GbRet GbArgumentOperation_AddValue(GbArgumentOperation *thiz, const GbJsonValue *value);

/**
 * 解析 wire 参数列表到 GbList（元素 GbArgumentOperation*）：
 *   - 标准形态 [{"piid": N, "values": [...]}, ...]
 *   - 紧凑形态 {"#N": [...]}
 * 也接受 Java 的“仅 piid 整数”元素（无值）。
 * out 必须是已 Construct 的 GbList（元素所有权交给 out，需自带 delete listener）。
 */
GB_MODEL_API
GbRet GbArgumentOperations_Decode(const GbJsonValue *wire, GbList *out, bool *compact);

/** 按 compact 编码参数列表，返回新 wire 值（调用方持有）。 */
GB_MODEL_API
GbJsonValue * GbArgumentOperations_Encode(const GbList *operations, bool compact);

/** 给 GbArgumentOperation* 列表安装删除监听（Dispose/Clear 时释放参数）。 */
GB_MODEL_API
GbRet GbArgumentOperations_SetDeleteListener(GbList *operations);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_OPERATION_ARGUMENT_OPERATION_H */
