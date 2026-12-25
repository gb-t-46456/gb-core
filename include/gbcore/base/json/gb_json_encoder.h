/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_ENCODER_H
#define GB_BASE_JSON_ENCODER_H

#include <gbcore/base/buffer/gb_buffer.h>
#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

/* Receives the encoded text in order.  Return a failed GbRet to
 * abort encoding. */
typedef GbRet (*JsonOutput)(const char *data, size_t length, void *context);

GB_BASE_API GbRet GbJsonEncoder_Encode(const GbJsonObject *object,
                                             bool pretty,
                                             JsonOutput output,
                                             void *context);

GB_BASE_API GbRet GbJsonEncoder_EncodeToBuffer(const GbJsonObject *object,
                                                     bool pretty,
                                                     GbBuffer *buffer);

/* Encode into a newly allocated NUL terminated string; release it with
 * gb_free().  Returns NULL on failure. */
GB_BASE_API char *GbJsonEncoder_ToString(const GbJsonObject *object, bool pretty);

GB_END_DECLS

#endif /* GB_BASE_JSON_ENCODER_H */
