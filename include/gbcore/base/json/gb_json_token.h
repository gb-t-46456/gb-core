/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_TOKEN_H
#define GB_BASE_JSON_TOKEN_H

#include <gbcore/base/gb_base.h>

GB_BEGIN_DECLS

typedef enum
{
    GB_JSON_TOKEN_INVALID       = 0,
    GB_JSON_TOKEN_OBJECT_START  = 1,
    GB_JSON_TOKEN_OBJECT_END    = 2,
    GB_JSON_TOKEN_ARRAY_START   = 3,
    GB_JSON_TOKEN_ARRAY_END     = 4,
    GB_JSON_TOKEN_COMMA         = 5,
    GB_JSON_TOKEN_COLON         = 6,
    GB_JSON_TOKEN_NULL          = 7,
    GB_JSON_TOKEN_TRUE          = 8,
    GB_JSON_TOKEN_FALSE         = 9,
    GB_JSON_TOKEN_STRING        = 10,
    GB_JSON_TOKEN_NUMBER        = 11
} JsonTokenType;

/* offset/length address the raw token inside the source string.  For
 * strings the quotes are included. */
typedef struct
{
    JsonTokenType type;
    size_t offset;
    size_t length;
} GbJsonToken;

GB_BASE_API GbJsonToken *GbJsonToken_New(JsonTokenType type, size_t offset, size_t length);
GB_BASE_API void GbJsonToken_Delete(GbJsonToken *token);
GB_BASE_API const char *GbJsonTokenType_ToString(JsonTokenType type);

GB_END_DECLS

#endif /* GB_BASE_JSON_TOKEN_H */
