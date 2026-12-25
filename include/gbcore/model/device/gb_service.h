/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_SERVICE_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_SERVICE_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/operation/gb_property_operation.h>
#include <gbcore/model/operation/gb_action_operation.h>
#include <gbcore/model/operation/gb_event_operation.h>
#include <gbcore/model/device/gb_urn.h>
#include <gbcore/model/device/gb_property.h>
#include <gbcore/model/device/gb_action.h>
#include <gbcore/model/device/gb_event.h>

GB_BEGIN_DECLS

typedef struct
{
    uint16_t            iid;
    GbUrn                 type;
    char                 *type_urn;
    char                 *description;
    GbList            properties;
    GbList            actions;
    GbList            events;
} GbService;

GB_MODEL_API
GbService* GbService_New(uint16_t iid);

GB_MODEL_API
GbService* GbService_NewInstance(uint16_t iid, const char *ns, const char *name, uint32_t uuid, const char *vendor);

GB_MODEL_API
void GbService_Delete(GbService *thiz);

/** 设置服务的原始类型 URN（内部拷贝）。 */
GB_MODEL_API
void GbService_SetTypeUrn(GbService *thiz, const char *type_urn);

/** 设置服务描述（内部拷贝）。 */
GB_MODEL_API
void GbService_SetDescription(GbService *thiz, const char *description);

GB_MODEL_API
GbProperty *GbService_GetProperty(GbService *thiz, uint16_t iid);

GB_MODEL_API
GbAction *GbService_GetAction(GbService *thiz, uint16_t iid);

GB_MODEL_API
GbEvent *GbService_GetEvent(GbService *thiz, uint16_t iid);

GB_MODEL_API
bool GbService_CheckValue(GbService *thiz, GbPropertyOperation * o);

GB_MODEL_API
bool GbService_CheckResult(GbService *thiz, GbActionOperation * o);

GB_MODEL_API
void GbService_TryRead(GbService *thiz, GbPropertyOperation * o);

GB_MODEL_API
void GbService_TryWrite(GbService *thiz, GbPropertyOperation * o);

GB_MODEL_API
void GbService_TryInvoke(GbService *thiz, GbActionOperation * o);

GB_MODEL_API
void GbService_TryChange(GbService *thiz, GbPropertyOperation *o, bool save);

GB_MODEL_API
void GbService_TryProduce(GbService *thiz, GbEventOperation *o);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_SERVICE_H */
