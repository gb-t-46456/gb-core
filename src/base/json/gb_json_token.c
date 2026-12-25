/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_token.h>
#include <gbcore/base/portable/gb_alloc.h>

GbJsonToken *GbJsonToken_New(JsonTokenType type, size_t offset, size_t length)
{
    GbJsonToken *token = (GbJsonToken *)gb_malloc(sizeof(GbJsonToken));

    if (token == NULL)
    {
        return NULL;
    }

    token->type = type;
    token->offset = offset;
    token->length = length;

    return token;
}

void GbJsonToken_Delete(GbJsonToken *token)
{
    gb_free(token);
}

const char *GbJsonTokenType_ToString(JsonTokenType type)
{
    switch (type)
    {
        case GB_JSON_TOKEN_OBJECT_START: return "{";
        case GB_JSON_TOKEN_OBJECT_END:   return "}";
        case GB_JSON_TOKEN_ARRAY_START:  return "[";
        case GB_JSON_TOKEN_ARRAY_END:    return "]";
        case GB_JSON_TOKEN_COMMA:        return ",";
        case GB_JSON_TOKEN_COLON:        return ":";
        case GB_JSON_TOKEN_NULL:         return "null";
        case GB_JSON_TOKEN_TRUE:         return "true";
        case GB_JSON_TOKEN_FALSE:        return "false";
        case GB_JSON_TOKEN_STRING:       return "string";
        case GB_JSON_TOKEN_NUMBER:       return "number";
        default:                      return "invalid";
    }
}
