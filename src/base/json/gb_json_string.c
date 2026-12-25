/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/portable/gb_alloc.h>

GbJsonString *GbJsonString_NewLength(const char *value, size_t length)
{
    GbJsonString *string = NULL;

    if (value == NULL && length > 0)
    {
        return NULL;
    }

    string = (GbJsonString *)gb_malloc(sizeof(GbJsonString));
    if (string == NULL)
    {
        return NULL;
    }

    string->value = (char *)gb_malloc(length + 1U);
    if (string->value == NULL)
    {
        gb_free(string);
        return NULL;
    }

    if (length > 0)
    {
        memcpy(string->value, value, length);
    }

    string->value[length] = '\0';
    string->length = length;

    return string;
}

GbJsonString *GbJsonString_New(const char *value)
{
    if (value == NULL)
    {
        return NULL;
    }

    return GbJsonString_NewLength(value, strlen(value));
}

void GbJsonString_Delete(GbJsonString *string)
{
    if (string == NULL)
    {
        return;
    }

    gb_free(string->value);
    string->value = NULL;
    string->length = 0;
    gb_free(string);
}

bool GbJsonString_Equals(const GbJsonString *string, const GbJsonString *other)
{
    if (string == other)
    {
        return true;
    }

    if (string == NULL || other == NULL)
    {
        return false;
    }

    if (string->length != other->length)
    {
        return false;
    }

    if (string->length == 0)
    {
        return true;
    }

    return memcmp(string->value, other->value, string->length) == 0;
}

const char *GbJsonString_GetValue(const GbJsonString *string)
{
    return (string != NULL) ? string->value : NULL;
}

size_t GbJsonString_GetLength(const GbJsonString *string)
{
    return (string != NULL) ? string->length : 0U;
}
