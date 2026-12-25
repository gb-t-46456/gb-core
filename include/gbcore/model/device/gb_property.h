/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_urn.h>
#include <gbcore/model/device/gb_access.h>
#include <gbcore/model/device/gb_format.h>
#include <gbcore/model/device/gb_value_list.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/operation/gb_property_operation.h>
#include <gbcore/base/container/gb_list.h>

GB_BEGIN_DECLS

typedef struct {
    uint16_t iid;
    GbUrn type;
    char *type_urn;
    char *description;
    GbFormat format;
    GbAccess access;
    GbValueList *valueList;
    GbValueRange *valueRange;
    char *unit; /* 单位字符串，可为自定义任意单位；NULL 表示无 */
    double scale; /* 缩放系数；GB_MODEL_FORMAT_SCALED16 / GB_MODEL_FORMAT_SCALED32 必须大于 0 */
    uint16_t maxLength; /* GB_MODEL_FORMAT_STRING 最大长度，0 表示不限制 */
    GbJsonValue *value;
    GbList members; /* 组合属性(GB_MODEL_FORMAT_COMBINATION)的成员 GbProperty* 列表（非持有） */
} GbProperty;

GB_MODEL_API
GbProperty *GbProperty_New(uint16_t iid);

GB_MODEL_API
GbProperty *GbProperty_NewInstance(
    uint16_t iid,
    const char *ns,
    const char *name,
    uint32_t uuid,
    const char *vendor,
    GbFormat format,
    GbAccess access,
    const char * unit
);

GB_MODEL_API
void GbProperty_Delete(GbProperty *thiz);

/** 设置属性的原始类型 URN（内部拷贝）。 */
GB_MODEL_API
void GbProperty_SetTypeUrn(GbProperty *thiz, const char *type_urn);

/** 设置属性描述（内部拷贝）。 */
GB_MODEL_API
void GbProperty_SetDescription(GbProperty *thiz, const char *description);

/** 设置属性单位（字符串，可为自定义任意单位）。内部拷贝；NULL 清除单位。 */
GB_MODEL_API
void GbProperty_SetUnit(GbProperty *thiz, const char *unit);

/** 设置属性缩放系数（GB_MODEL_FORMAT_SCALED16 / GB_MODEL_FORMAT_SCALED32 必须设置，实际值 = 原始值 * scale）。 */
GB_MODEL_API
void GbProperty_SetScale(GbProperty *thiz, double scale);

/** 组合属性：添加一个成员属性（非持有引用，成员须存活于同服务）。 */
GB_MODEL_API
GbRet GbProperty_MemberAdd(GbProperty *thiz, GbProperty *member);

GB_MODEL_API
uint32_t GbProperty_GetMemberCount(GbProperty *thiz);

GB_MODEL_API
GbProperty *GbProperty_GetMemberAt(GbProperty *thiz, uint32_t index);

GB_MODEL_API
bool GbProperty_CheckValue(GbProperty *thiz, GbJsonValue *value);

GB_MODEL_API
void GbProperty_TryRead(GbProperty *thiz, GbPropertyOperation *o);

GB_MODEL_API
void GbProperty_TryWrite(GbProperty *thiz, GbPropertyOperation *o);

GB_MODEL_API
void GbProperty_TryChange(GbProperty *thiz, GbPropertyOperation *o, bool save);

// GB_MODEL_API
// void GbProperty_TrySubscribe(GbProperty *thiz, GbPropertyOperation *o);

// GB_MODEL_API
// void GbProperty_TryUnsubscribe(GbProperty *thiz, GbPropertyOperation *o);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_H */
