/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_DEVICE_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_DEVICE_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/base/container/gb_list.h>

GB_BEGIN_DECLS

typedef struct
{
    uint16_t                    index;
    GbList                    services;
} GbDevice;

GB_MODEL_API
GbDevice* GbDevice_New(void);

GB_MODEL_API
void GbDevice_Delete(GbDevice *thiz);

GB_MODEL_API
GbRet GbDevice_Construct(GbDevice *thiz);

GB_MODEL_API
void GbDevice_Dispose(GbDevice *thiz);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_DEVICE_H */
