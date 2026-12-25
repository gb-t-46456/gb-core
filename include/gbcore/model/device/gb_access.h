/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_ACCESS_ACCESS_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_ACCESS_ACCESS_H

#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

typedef uint8_t GbAccess;

#define GB_ACCESS_READ         ((uint8_t)0x01)
#define GB_ACCESS_WRITE        ((uint8_t)0x02)
#define GB_ACCESS_NOTIFY       ((uint8_t)0x04)
#define GB_ACCESS_ARGUMENT     ((uint8_t)0x08)
#define GB_ACCESS_SCENE        ((uint8_t)0x10)
#define GB_ACCESS_TIMED_WRITE  ((uint8_t)0x20)
#define GB_ACCESS_RW           ((GbAccess)((uint32_t)GB_ACCESS_READ | (uint32_t)GB_ACCESS_WRITE))
#define GB_ACCESS_RN           ((GbAccess)((uint32_t)GB_ACCESS_READ | (uint32_t)GB_ACCESS_NOTIFY))
#define GB_ACCESS_WN           ((GbAccess)((uint32_t)GB_ACCESS_WRITE | (uint32_t)GB_ACCESS_NOTIFY))
#define GB_ACCESS_RWN          ((GbAccess)(((uint32_t)GB_ACCESS_READ | (uint32_t)GB_ACCESS_WRITE) | (uint32_t)GB_ACCESS_NOTIFY))

GB_MODEL_API
GbAccess GbAccess_FromJsonArray(GbJsonArray *array);

GB_MODEL_API
bool GbAccess_IsReadable(GbAccess access);

GB_MODEL_API
bool GbAccess_IsWritable(GbAccess access);

GB_MODEL_API
bool GbAccess_IsNotifiable(GbAccess access);

GB_MODEL_API
bool GbAccess_IsArgument(GbAccess access);

GB_MODEL_API
bool GbAccess_IsScene(GbAccess access);

GB_MODEL_API
bool GbAccess_IsTimedWrite(GbAccess access);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_ACCESS_ACCESS_H */
