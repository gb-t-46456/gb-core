/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/model/device/gb_access.h>

GbAccess GbAccess_FromJsonArray(GbJsonArray *array)
{
    GbAccess access = 0;
    bool write = false;
    bool timed_write = false;

    GB_RETURN_VAL_IF_FAIL(array, 0);

    for (uint32_t i = 0; i < array->values.size; ++i)
    {
        GbJsonValue *v = GbList_GetAt(&array->values, i);
        if (v->type != GB_JSON_STRING)
        {
            break;
        }

        if (GB_STR_EQUAL("read", v->data.string->value))
        {
            access |= GB_ACCESS_READ;
        }

        else if (GB_STR_EQUAL("write", v->data.string->value))
        {
            write = true;
        }

        else if (GB_STR_EQUAL("timed-write", v->data.string->value))
        {
            timed_write = true;
        }

        else if (GB_STR_EQUAL("notify", v->data.string->value))
        {
            access |= GB_ACCESS_NOTIFY;
        }

        else if (GB_STR_EQUAL("argument", v->data.string->value))
        {
            access |= GB_ACCESS_ARGUMENT;
        }

        else if (GB_STR_EQUAL("scene", v->data.string->value))
        {
            access |= GB_ACCESS_SCENE;
        }
    }

    if (write && timed_write)
    {
        return 0;
    }

    if (write)
    {
        access |= GB_ACCESS_WRITE;
    }

    if (timed_write)
    {
        access |= GB_ACCESS_TIMED_WRITE;
    }

    return access;
}

bool GbAccess_IsReadable(GbAccess access)
{
    return ((access & GB_ACCESS_READ) != 0);
}

bool GbAccess_IsWritable(GbAccess access)
{
    return ((access & (GB_ACCESS_WRITE | GB_ACCESS_TIMED_WRITE)) != 0);
}

bool GbAccess_IsNotifiable(GbAccess access)
{
    return ((access & GB_ACCESS_NOTIFY) != 0);
}

bool GbAccess_IsArgument(GbAccess access)
{
    return ((access & GB_ACCESS_ARGUMENT) != 0);
}

bool GbAccess_IsScene(GbAccess access)
{
    return ((access & GB_ACCESS_SCENE) != 0);
}

bool GbAccess_IsTimedWrite(GbAccess access)
{
    return ((access & GB_ACCESS_TIMED_WRITE) != 0);
}
