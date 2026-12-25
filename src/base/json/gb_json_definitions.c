/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_definitions.h>

const char *GbJsonValueType_ToString(GbJsonValueType type)
{
    switch (type)
    {
        case GB_JSON_UNDEFINED: return "undefined";
        case GB_JSON_STRING:    return "string";
        case GB_JSON_NUMBER:    return "number";
        case GB_JSON_OBJECT:    return "object";
        case GB_JSON_ARRAY:     return "array";
        case GB_JSON_BOOLEAN:   return "boolean";
        case GB_JSON_NULL:      return "null";
        default:             return "unknown";
    }
}
