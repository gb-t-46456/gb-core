/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_URN_URN_TYPE_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_URN_URN_TYPE_H

#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef enum
{
    GB_MODEL_URN_UNDEFINED   = 0,
    GB_MODEL_URN_DEVICE      = 1,
    GB_MODEL_URN_SERVICE     = 2,
    GB_MODEL_URN_PROPERTY    = 3,
    GB_MODEL_URN_ACTION      = 4,
    GB_MODEL_URN_EVENT       = 5,
} GbUrnType;

GB_MODEL_API
GbUrnType GbUrnType_Retrieve(const char *string);

GB_MODEL_API
const char * GbUrnType_ToString(GbUrnType type);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_URN_URN_TYPE_H */
