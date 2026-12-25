/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_XID_XID3_H
#define GB_MODEL_IOT_TYPEDEF_XID_XID3_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_model_constant.h>

GB_BEGIN_DECLS

typedef struct
{
    char                did[GB_MODEL_DEVICE_ID_LENGTH];
    uint16_t            siid;
    uint16_t            iid;
    uint16_t            aid;                            /** homekit accessory id */
} GbXid3;

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_XID_XID3_H */
