/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_boolean.h>
#include <gbcore/base/portable/gb_alloc.h>

GbJsonBoolean *GbJsonBoolean_New(bool value)
{
    GbJsonBoolean *boolean = (GbJsonBoolean *)gb_malloc(sizeof(GbJsonBoolean));

    if (boolean == NULL)
    {
        return NULL;
    }

    boolean->value = value;
    return boolean;
}

void GbJsonBoolean_Delete(GbJsonBoolean *boolean)
{
    gb_free(boolean);
}

bool GbJsonBoolean_Equals(const GbJsonBoolean *boolean, const GbJsonBoolean *other)
{
    if (boolean == other)
    {
        return true;
    }

    if (boolean == NULL || other == NULL)
    {
        return false;
    }

    return boolean->value == other->value;
}

bool GbJsonBoolean_GetValue(const GbJsonBoolean *boolean)
{
    return (boolean != NULL) && boolean->value;
}
