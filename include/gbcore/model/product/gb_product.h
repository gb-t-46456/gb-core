/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_PRODUCT_PRODUCT_H
#define GB_MODEL_IOT_TYPEDEF_PRODUCT_PRODUCT_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_device.h>
#include <gbcore/model/operation/gb_action_operation.h>
#include <gbcore/model/operation/gb_event_operation.h>
#include <gbcore/model/product/gb_product_config.h>
#include <gbcore/model/device/gb_action_handler.h>
#include <gbcore/model/product/gb_identify_listener.h>
#include <gbcore/model/device/gb_property_handler.h>
#include <gbcore/model/device/gb_event_observer.h>
#include <gbcore/model/device/gb_property_observer.h>
#include <gbcore/model/product/gb_send.h>

GB_BEGIN_DECLS

typedef struct
{
    GbProductConfig config;
    GbDevice device;
    char *type_urn;
    char *description;
    GbPropertyOnGet onGet;
    GbPropertyOnSet onSet;
    GbActionOnInvoke onInvoke;
    GbIdentifyListener identifyListener;
    GbPropertyObserver onPropertyChanged;
    GbEventObserver onEventOccurred;
    uint32_t stanzaId;
    void *context;
    GbDataSend send;
    void *sendCtx;
} GbProduct;

GB_MODEL_API
GbProduct *GbProduct_New(void);

GB_MODEL_API
void GbProduct_Delete(GbProduct *thiz);

/** 设置产品类型 URN（原始字符串，内部拷贝）。 */
GB_MODEL_API
void GbProduct_SetTypeUrn(GbProduct *thiz, const char *type_urn);

/** 设置产品描述（内部拷贝；NULL 或空串清除）。 */
GB_MODEL_API
void GbProduct_SetDescription(GbProduct *thiz, const char *description);

GB_MODEL_API
bool GbProduct_CheckHandler(GbProduct *thiz);

GB_MODEL_API
void GbProduct_GetNextStanzaId(GbProduct *thiz, char *buf, size_t size);

/*
 * 把某属性(siid.piid)的新值 value 作为 properties-changed 通知发送到对端。
 * 校验属性可通知、取值合法后才发送；否则跳过并告警。
 *
 * 注意：不接管 value 的所有权——内部会深拷一份，调用方负责在返回后释放传入的 value。
 */
GB_MODEL_API
void GbProduct_ChangePropertyValue(GbProduct *thiz, int siid, int piid, GbJsonValue *value);

GB_MODEL_API
void GbProduct_NotifyEventOccurred(GbProduct *thiz, int siid, int eiid, GbJsonArray * arguments);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_PRODUCT_PRODUCT_H */
