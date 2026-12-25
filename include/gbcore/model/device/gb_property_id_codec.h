/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_XID_CODEC_PROPERTY_ID_CODEC_H
#define GB_MODEL_IOT_TYPEDEF_XID_CODEC_PROPERTY_ID_CODEC_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/xid/gb_xid3_codec.h>

GB_BEGIN_DECLS

#define GbPropertyId_FromString(x, y)   GbXid3_FromString(x, y)
#define GbPropertyId_ToString(x, y)     GbXid3_ToString(x, y)

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_XID_CODEC_PROPERTY_ID_CODEC_H */
