/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/device/gb_format.h>

#define GB_MODEL_FORMAT_STRING_UNDEFINED   "undefined"
#define GB_MODEL_FORMAT_STRING_BOOL        "bool"
#define GB_MODEL_FORMAT_STRING_STRING      "string"
#define GB_MODEL_FORMAT_STRING_FLOAT       "float"
#define GB_MODEL_FORMAT_STRING_UINT8       "uint8"
#define GB_MODEL_FORMAT_STRING_UINT16      "uint16"
#define GB_MODEL_FORMAT_STRING_UINT32      "uint32"
#define GB_MODEL_FORMAT_STRING_INT8        "int8"
#define GB_MODEL_FORMAT_STRING_INT16       "int16"
#define GB_MODEL_FORMAT_STRING_INT32       "int32"
#define GB_MODEL_FORMAT_STRING_INT64       "int64"
#define GB_MODEL_FORMAT_STRING_HEX         "hex"
#define GB_MODEL_FORMAT_STRING_TLV8        "tlv8"
#define GB_MODEL_FORMAT_STRING_INT         "int"
#define GB_MODEL_FORMAT_STRING_COMBINATION "combination"
#define GB_MODEL_FORMAT_STRING_TIMESTAMP   "timestamp"
#define GB_MODEL_FORMAT_STRING_BITMAP8     "8-bitmap"
#define GB_MODEL_FORMAT_STRING_BITMAP16    "16-bitmap"
#define GB_MODEL_FORMAT_STRING_BITMAP32    "32-bitmap"
#define GB_MODEL_FORMAT_STRING_BITMASK8    "bitmask8"
#define GB_MODEL_FORMAT_STRING_BITMASK16   "bitmask16"
#define GB_MODEL_FORMAT_STRING_SCALED16    "scaled16"
#define GB_MODEL_FORMAT_STRING_SCALED32    "scaled32"

const char * GbFormat_ToString(GbFormat type)
{
    switch (type)
    {
        case GB_MODEL_FORMAT_BOOL:
            return GB_MODEL_FORMAT_STRING_BOOL;

        case GB_MODEL_FORMAT_FLOAT:
            return GB_MODEL_FORMAT_STRING_FLOAT;

        case GB_MODEL_FORMAT_STRING:
            return GB_MODEL_FORMAT_STRING_STRING;

        case GB_MODEL_FORMAT_UINT8:
            return GB_MODEL_FORMAT_STRING_UINT8;

        case GB_MODEL_FORMAT_UINT16:
            return GB_MODEL_FORMAT_STRING_UINT16;

        case GB_MODEL_FORMAT_UINT32:
            return GB_MODEL_FORMAT_STRING_UINT32;

        case GB_MODEL_FORMAT_INT8:
            return GB_MODEL_FORMAT_STRING_INT8;

        case GB_MODEL_FORMAT_INT16:
            return GB_MODEL_FORMAT_STRING_INT16;

        case GB_MODEL_FORMAT_INT32:
            return GB_MODEL_FORMAT_STRING_INT32;

        case GB_MODEL_FORMAT_INT64:
            return GB_MODEL_FORMAT_STRING_INT64;

        case GB_MODEL_FORMAT_HEX:
            return GB_MODEL_FORMAT_STRING_HEX;

        case GB_MODEL_FORMAT_TLV8:
            return GB_MODEL_FORMAT_STRING_TLV8;

        case GB_MODEL_FORMAT_INT:
            return GB_MODEL_FORMAT_STRING_INT;

        case GB_MODEL_FORMAT_COMBINATION:
            return GB_MODEL_FORMAT_STRING_COMBINATION;

        case GB_MODEL_FORMAT_TIMESTAMP:
            return GB_MODEL_FORMAT_STRING_TIMESTAMP;

        case GB_MODEL_FORMAT_BITMAP8:
            return GB_MODEL_FORMAT_STRING_BITMAP8;

        case GB_MODEL_FORMAT_BITMAP16:
            return GB_MODEL_FORMAT_STRING_BITMAP16;

        case GB_MODEL_FORMAT_BITMAP32:
            return GB_MODEL_FORMAT_STRING_BITMAP32;

        case GB_MODEL_FORMAT_BITMASK8:
            return GB_MODEL_FORMAT_STRING_BITMASK8;

        case GB_MODEL_FORMAT_BITMASK16:
            return GB_MODEL_FORMAT_STRING_BITMASK16;

        case GB_MODEL_FORMAT_SCALED16:
            return GB_MODEL_FORMAT_STRING_SCALED16;

        case GB_MODEL_FORMAT_SCALED32:
            return GB_MODEL_FORMAT_STRING_SCALED32;

        default:
            break;
    }

    return GB_MODEL_FORMAT_STRING_UNDEFINED;
}

GbFormat GbFormat_FromString(const char *value)
{
    GB_BASE_LOG_DEBUG("GbFormat_FromString: %s", value);

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_BOOL, value))
    {
        return GB_MODEL_FORMAT_BOOL;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_UINT8, value))
    {
        return GB_MODEL_FORMAT_UINT8;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_UINT16, value))
    {
        return GB_MODEL_FORMAT_UINT16;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_UINT32, value))
    {
        return GB_MODEL_FORMAT_UINT32;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_INT8, value))
    {
        return GB_MODEL_FORMAT_INT8;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_INT16, value))
    {
        return GB_MODEL_FORMAT_INT16;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_INT32, value))
    {
        return GB_MODEL_FORMAT_INT32;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_FLOAT, value))
    {
        return GB_MODEL_FORMAT_FLOAT;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_INT64, value))
    {
        return GB_MODEL_FORMAT_INT64;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_STRING, value))
    {
        return GB_MODEL_FORMAT_STRING;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_HEX, value))
    {
        return GB_MODEL_FORMAT_HEX;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_TLV8, value))
    {
        return GB_MODEL_FORMAT_TLV8;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_INT, value))
    {
        return GB_MODEL_FORMAT_INT;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_COMBINATION, value))
    {
        return GB_MODEL_FORMAT_COMBINATION;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_TIMESTAMP, value))
    {
        return GB_MODEL_FORMAT_TIMESTAMP;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_BITMAP8, value))
    {
        return GB_MODEL_FORMAT_BITMAP8;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_BITMAP16, value))
    {
        return GB_MODEL_FORMAT_BITMAP16;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_BITMAP32, value))
    {
        return GB_MODEL_FORMAT_BITMAP32;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_BITMASK8, value))
    {
        return GB_MODEL_FORMAT_BITMASK8;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_BITMASK16, value))
    {
        return GB_MODEL_FORMAT_BITMASK16;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_SCALED16, value))
    {
        return GB_MODEL_FORMAT_SCALED16;
    }

    if (GB_STR_EQUAL(GB_MODEL_FORMAT_STRING_SCALED32, value))
    {
        return GB_MODEL_FORMAT_SCALED32;
    }

    return GB_MODEL_FORMAT_UNDEFINED;
}

bool GbFormat_CheckInteger(GbFormat format, long value)
{
    /*
     * 范围常量一律用 64 位：目标板是 ILP32（long 只有 32 位），
     * 0xFFFFFFFF 赋给 long 会回绕成 -1，导致 uint32 属性任何非负数
     * 都被判非法（宿主机 LP64 上测不出来）。
     */
    int64_t min = 0;
    int64_t max = 0;

    switch (format)
    {
        case GB_MODEL_FORMAT_UINT8:
            min = 0;
            max = 0xFF;
            break;

        case GB_MODEL_FORMAT_UINT16:
            min = 0;
            max = 0xFFFF;
            break;

        case GB_MODEL_FORMAT_UINT32:
            min = 0;
            max = 4294967295LL;   /* UINT32_MAX */
            break;

        case GB_MODEL_FORMAT_INT8:
            min = 0 - 0x7F;
            max = 0x7F;
            break;

        case GB_MODEL_FORMAT_INT16:
            min = 0 - 0x7FFF;
            max = 0x7FFF;
            break;

        case GB_MODEL_FORMAT_INT32:
            min = -2147483648LL;  /* INT32_MIN */
            max = 2147483647LL;   /* INT32_MAX */
            break;

        case GB_MODEL_FORMAT_INT64:
            return true;

        case GB_MODEL_FORMAT_TIMESTAMP:
            return true;

        case GB_MODEL_FORMAT_BITMAP8:
            min = 0;
            max = 0xFF;
            break;

        case GB_MODEL_FORMAT_BITMAP16:
            min = 0;
            max = 0xFFFF;
            break;

        case GB_MODEL_FORMAT_BITMAP32:
            min = 0;
            max = 4294967295LL;   /* UINT32_MAX */
            break;

        case GB_MODEL_FORMAT_BITMASK8:
            min = 0;
            max = 0xFF;
            break;

        case GB_MODEL_FORMAT_BITMASK16:
            min = 0;
            max = 0xFFFF;
            break;

        case GB_MODEL_FORMAT_SCALED16:
            min = -32768;         /* INT16_MIN */
            max = 32767;          /* INT16_MAX */
            break;

        case GB_MODEL_FORMAT_SCALED32:
            min = -2147483648LL;  /* INT32_MIN */
            max = 2147483647LL;   /* INT32_MAX */
            break;

        case GB_MODEL_FORMAT_INT:
            return true;

        default:
            return false;
    }

    return ((int64_t)value >= min && (int64_t)value <= max);
}
