/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_CONSTRAINT_VALUE_RANGE_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_CONSTRAINT_VALUE_RANGE_H

#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef struct
{
    GbJsonValue   *min;
    GbJsonValue   *max;
    GbJsonValue   *step;
} GbValueRange;

GB_MODEL_API
GbValueRange* GbValueRange_New(GbJsonValue *min, GbJsonValue *max, GbJsonValue *step);

GB_MODEL_API
GbValueRange* GbValueRange_NewFrom(GbJsonArray *range);

GB_MODEL_API
void GbValueRange_Delete(GbValueRange *thiz);

GB_MODEL_API
bool GbValueRange_CheckValue(GbValueRange *thiz, GbJsonValue *value);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_CONSTRAINT_VALUE_RANGE_H */
