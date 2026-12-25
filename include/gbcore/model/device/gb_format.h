/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_FORMAT_FORMAT_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_FORMAT_FORMAT_H

#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef enum
{
    GB_MODEL_FORMAT_UNDEFINED  = 0,
    GB_MODEL_FORMAT_BOOL       = 1,
    GB_MODEL_FORMAT_STRING     = 2,
    GB_MODEL_FORMAT_FLOAT      = 3,
    GB_MODEL_FORMAT_UINT8      = 4,
    GB_MODEL_FORMAT_UINT16     = 5,
    GB_MODEL_FORMAT_UINT32     = 6,
    GB_MODEL_FORMAT_INT8       = 7,
    GB_MODEL_FORMAT_INT16      = 8,
    GB_MODEL_FORMAT_INT32      = 9,
    GB_MODEL_FORMAT_INT64      = 10,
    GB_MODEL_FORMAT_HEX        = 11,
    GB_MODEL_FORMAT_TLV8       = 12,
    GB_MODEL_FORMAT_INT        = 13,
    GB_MODEL_FORMAT_COMBINATION = 14,
    GB_MODEL_FORMAT_TIMESTAMP  = 15,
    GB_MODEL_FORMAT_BITMAP8    = 16,
    GB_MODEL_FORMAT_BITMAP16   = 17,
    GB_MODEL_FORMAT_BITMAP32   = 18,
    GB_MODEL_FORMAT_BITMASK8   = 19,
    GB_MODEL_FORMAT_BITMASK16  = 20,
    GB_MODEL_FORMAT_SCALED16   = 21,
    GB_MODEL_FORMAT_SCALED32   = 22,
} GbFormat;

GB_MODEL_API
const char * GbFormat_ToString(GbFormat type);

GB_MODEL_API
GbFormat GbFormat_FromString(const char *value);

GB_MODEL_API
bool GbFormat_CheckInteger(GbFormat format, long value);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_FORMAT_FORMAT_H */
