/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_ACTION_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_ACTION_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/operation/gb_action_operation.h>
#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_urn.h>

GB_BEGIN_DECLS

typedef struct
{
    uint16_t            iid;
    GbUrn                 type;
    char                 *type_urn;
    char                 *description;
    GbList            in;
    GbList            out;
    void *              service;
} GbAction;

GB_MODEL_API
GbAction* GbAction_New(uint16_t iid);

GB_MODEL_API
GbAction* GbAction_NewInstance(uint16_t iid, const char *ns, const char *name, uint32_t uuid, const char *vendor);

GB_MODEL_API
void GbAction_Delete(GbAction *thiz);

/** 设置动作的原始类型 URN（内部拷贝）。 */
GB_MODEL_API
void GbAction_SetTypeUrn(GbAction *thiz, const char *type_urn);

/** 设置动作描述（内部拷贝）。 */
GB_MODEL_API
void GbAction_SetDescription(GbAction *thiz, const char *description);

GB_MODEL_API
GbRet GbAction_InAdd(GbAction *thiz, uint16_t iid);

/** 带 repeat 范围的入参（等价于 spec 的 repeat: [min, max]）。 */
GB_MODEL_API
GbRet GbAction_InAddEx(GbAction *thiz, uint16_t iid, uint16_t min, uint16_t max);

GB_MODEL_API
GbRet GbAction_OutAdd(GbAction *thiz, uint16_t iid);

GB_MODEL_API
GbRet GbAction_OutAddEx(GbAction *thiz, uint16_t iid, uint16_t min, uint16_t max);

GB_MODEL_API
void GbAction_TryInvoke(GbAction *thiz, GbActionOperation *o);

GB_MODEL_API
void GbAction_CheckResult(GbAction *thiz, GbActionOperation *o);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_ACTION_H */
