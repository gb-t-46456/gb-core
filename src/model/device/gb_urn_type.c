/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/model/device/gb_urn_type.h>

#define STRING_UNDEFINED    "undefined"
#define STRING_DEVICE       "device"
#define STRING_SERVICE      "service"
#define STRING_ACTION       "action"
#define STRING_EVENT        "event"
#define STRING_PROPERTY     "property"

GbUrnType GbUrnType_Retrieve(const char *string)
{
    if (GB_STR_EQUAL(STRING_DEVICE, string))
    {
        return GB_MODEL_URN_DEVICE;
    }

    if (GB_STR_EQUAL(STRING_SERVICE, string))
    {
        return GB_MODEL_URN_SERVICE;
    }

    if (GB_STR_EQUAL(STRING_ACTION, string))
    {
        return GB_MODEL_URN_ACTION;
    }

    if (GB_STR_EQUAL(STRING_EVENT, string))
    {
        return GB_MODEL_URN_EVENT;
    }

    if (GB_STR_EQUAL(STRING_PROPERTY, string))
    {
        return GB_MODEL_URN_PROPERTY;
    }

    return GB_MODEL_URN_UNDEFINED;
}

const char * GbUrnType_ToString(GbUrnType type)
{
    const char *p = NULL;

    switch (type)
    {
        case GB_MODEL_URN_DEVICE:
            p = STRING_DEVICE;
            break;

        case GB_MODEL_URN_SERVICE:
            p = STRING_SERVICE;
            break;

        case GB_MODEL_URN_PROPERTY:
            p = STRING_PROPERTY;
            break;

        case GB_MODEL_URN_ACTION:
            p = STRING_ACTION;
            break;

        case GB_MODEL_URN_EVENT:
            p = STRING_EVENT;
            break;

        case GB_MODEL_URN_UNDEFINED:
            p = STRING_UNDEFINED;
            break;
    }

    return p;
}
