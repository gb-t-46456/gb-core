/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_EVENT_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_EVENT_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/operation/gb_event_operation.h>
#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_urn.h>

GB_BEGIN_DECLS

typedef struct
{
    uint16_t            iid;
    GbUrn                 type;
    char                 *type_urn;
    char                 *description;
    GbList            arguments;
    void *              service;
} GbEvent;

GB_MODEL_API
GbEvent* GbEvent_New(uint16_t iid);

GB_MODEL_API
GbEvent* GbEvent_NewInstance(uint16_t iid, const char *ns, const char *name, uint32_t uuid, const char *vendor);

GB_MODEL_API
void GbEvent_Delete(GbEvent *thiz);

/** 设置事件的原始类型 URN（内部拷贝）。 */
GB_MODEL_API
void GbEvent_SetTypeUrn(GbEvent *thiz, const char *type_urn);

/** 设置事件描述（内部拷贝）。 */
GB_MODEL_API
void GbEvent_SetDescription(GbEvent *thiz, const char *description);

GB_MODEL_API
GbRet GbEvent_ArgumentAdd(GbEvent *thiz, uint16_t iid);

/** 带 repeat 范围的参数（等价于 spec 的 repeat: [min, max]）。 */
GB_MODEL_API
GbRet GbEvent_ArgumentAddEx(GbEvent *thiz, uint16_t iid, uint16_t min, uint16_t max);

GB_MODEL_API
void GbEvent_TryProduce(GbEvent *thiz, GbEventOperation *o);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_EVENT_H */
