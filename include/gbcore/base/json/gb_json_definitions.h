/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_DEFINITIONS_H
#define GB_BASE_JSON_DEFINITIONS_H

#include <gbcore/base/gb_base.h>
#include <gbcore/base/container/gb_list.h>
#include <gbcore/base/container/gb_map.h>

GB_BEGIN_DECLS

typedef struct
{
    bool value;
} GbJsonBoolean;

/* value is NUL terminated; length excludes the terminator and may differ
 * from strlen(value) when the string contains an embedded NUL. */
typedef struct
{
    char *value;
    size_t length;
} GbJsonString;

typedef enum
{
    GB_JSON_NUMBER_INTEGER = 0,
    GB_JSON_NUMBER_FLOAT   = 1
} GbJsonNumberType;

typedef union
{
    int32_t intValue;
    double floatValue;
} GbJsonNumberValue;

typedef struct
{
    GbJsonNumberType type;
    GbJsonNumberValue value;
} GbJsonNumber;

typedef struct
{
    GbList values; /* GbJsonValue* */
} GbJsonArray;

typedef struct
{
    GbMap data; /* key -> GbJsonValue* */
} GbJsonObject;

typedef enum
{
    GB_JSON_UNDEFINED = 0,
    GB_JSON_STRING    = 1,
    GB_JSON_NUMBER    = 2,
    GB_JSON_OBJECT    = 3,
    GB_JSON_ARRAY     = 4,
    GB_JSON_BOOLEAN   = 5,
    GB_JSON_NULL      = 6
} GbJsonValueType;

typedef union
{
    GbJsonString *string;
    GbJsonNumber *number;
    GbJsonObject *object;
    GbJsonArray *array;
    GbJsonBoolean *boolean;
} GbJsonValueData;

typedef struct
{
    GbJsonValueType type;
    GbJsonValueData data;
} GbJsonValue;

GB_BASE_API const char *GbJsonValueType_ToString(GbJsonValueType type);

GB_END_DECLS

#endif /* GB_BASE_JSON_DEFINITIONS_H */
