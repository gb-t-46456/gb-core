/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_XID_CODEC_XID3_CODEC_H
#define GB_MODEL_IOT_TYPEDEF_XID_CODEC_XID3_CODEC_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/xid/gb_xid3.h>

GB_BEGIN_DECLS

GB_MODEL_API
GbRet GbXid3_FromString(GbXid3 *xid, const char *string);
GB_MODEL_API
void GbXid3_ToString(char string[GB_MODEL_XID_LENGTH], GbXid3 *xid);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_XID_CODEC_XID3_CODEC_H */
