/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_ARGUMENT_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_ARGUMENT_H

#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef struct
{
    uint16_t            iid;
    uint16_t            minRepeat;
    uint16_t            maxRepeat;
} GbArgument;

GB_MODEL_API
GbArgument* GbArgument_New(void);

GB_MODEL_API
GbArgument* GbArgument_NewValue(uint16_t iid);

GB_MODEL_API
void GbArgument_Delete(GbArgument *thiz);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_ARGUMENT_H */
