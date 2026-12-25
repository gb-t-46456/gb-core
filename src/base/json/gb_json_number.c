/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/portable/gb_alloc.h>

GbJsonNumber *GbJsonNumber_NewInteger(int32_t value)
{
    GbJsonNumber *number = (GbJsonNumber *)gb_malloc(sizeof(GbJsonNumber));

    if (number == NULL)
    {
        return NULL;
    }

    number->type = GB_JSON_NUMBER_INTEGER;
    number->value.intValue = value;
    return number;
}

GbJsonNumber *GbJsonNumber_NewFloat(double value)
{
    GbJsonNumber *number = (GbJsonNumber *)gb_malloc(sizeof(GbJsonNumber));

    if (number == NULL)
    {
        return NULL;
    }

    number->type = GB_JSON_NUMBER_FLOAT;
    number->value.floatValue = value;
    return number;
}

void GbJsonNumber_Delete(GbJsonNumber *number)
{
    gb_free(number);
}

bool GbJsonNumber_Equals(const GbJsonNumber *number, const GbJsonNumber *other)
{
    double left = 0.0;
    double right = 0.0;

    if (number == other)
    {
        return true;
    }

    if (number == NULL || other == NULL)
    {
        return false;
    }

    if (number->type == GB_JSON_NUMBER_INTEGER && other->type == GB_JSON_NUMBER_INTEGER)
    {
        return number->value.intValue == other->value.intValue;
    }

    left = (number->type == GB_JSON_NUMBER_INTEGER)
        ? (double)number->value.intValue
        : number->value.floatValue;
    right = (other->type == GB_JSON_NUMBER_INTEGER)
        ? (double)other->value.intValue
        : other->value.floatValue;

    return left == right;
}

bool GbJsonNumber_IsInteger(const GbJsonNumber *number)
{
    return number != NULL && number->type == GB_JSON_NUMBER_INTEGER;
}

int32_t GbJsonNumber_GetInteger(const GbJsonNumber *number)
{
    if (number == NULL)
    {
        return 0;
    }

    return (number->type == GB_JSON_NUMBER_INTEGER)
        ? number->value.intValue
        : (int32_t)number->value.floatValue;
}

double GbJsonNumber_GetFloat(const GbJsonNumber *number)
{
    if (number == NULL)
    {
        return 0.0;
    }

    return (number->type == GB_JSON_NUMBER_INTEGER)
        ? (double)number->value.intValue
        : number->value.floatValue;
}
