/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/base/container/gb_map.h>
#include <gbcore/base/portable/gb_snprintf.h>
#include <gbcore/model/operation/gb_combination_value.h>

#define IID_KEY_LENGTH 16

static bool GbCombinationValue_ParseIid(const char *text, uint16_t *iid)
{
    char *end = NULL;
    long value = 0;

    if (text == NULL || text[0] == '\0')
    {
        return false;
    }

    value = strtol(text, &end, 10);
    if (end == NULL || *end != '\0')
    {
        return false;
    }

    if (value < 0 || value > 65535)
    {
        return false;
    }

    *iid = (uint16_t) value;
    return true;
}

static GbJsonValue * GbCombinationValue_DecodeMember(const GbJsonValue *wire)
{
    GbJsonValue *decoded = NULL;
    bool compact = false;

    GB_RETURN_VAL_IF_FAIL(wire, NULL);

    if (wire->type == GB_JSON_OBJECT || wire->type == GB_JSON_ARRAY)
    {
        decoded = GbCombinationValue_Decode(wire, &compact);
        if (decoded != NULL)
        {
            return decoded;
        }
    }

    return GbJsonValue_NewFrom(wire);
}

static GbJsonValue * GbCombinationValue_EncodeMember(const GbJsonValue *canonical, bool compact)
{
    GB_RETURN_VAL_IF_FAIL(canonical, NULL);

    if (canonical->type == GB_JSON_OBJECT)
    {
        return GbCombinationValue_Encode(canonical, compact);
    }

    return GbJsonValue_NewFrom(canonical);
}

static GbJsonValue * GbCombinationValue_DecodeObject(const GbJsonObject *wire, bool *compact)
{
    GbJsonObject *canonical = NULL;
    uint32_t size = 0;
    uint32_t i = 0;
    bool hasCompactKey = false;

    canonical = GbJsonObject_New();
    if (canonical == NULL)
    {
        return NULL;
    }

    size = GbMap_GetSize(&wire->data);
    for (i = 0; i < size; ++i)
    {
        GbMapItem *item = GbMap_GetItemAt(&wire->data, i);
        const char *key = NULL;
        const char *iidText = NULL;
        GbJsonValue *member = NULL;
        uint16_t iid = 0;
        char canonicalKey[IID_KEY_LENGTH];

        if (item == NULL)
        {
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        key = GbMapItem_GetKey(item);
        if (key == NULL)
        {
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        iidText = key;
        if (key[0] == '#')
        {
            hasCompactKey = true;
            iidText = key + 1;
        }

        if (! GbCombinationValue_ParseIid(iidText, &iid))
        {
            GB_BASE_LOG_ERROR("combination member key invalid: %s", key);
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        member = GbCombinationValue_DecodeMember((const GbJsonValue *) GbMapItem_GetValue(item));
        if (member == NULL)
        {
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        gb_snprintf(canonicalKey, sizeof(canonicalKey), "%u", (unsigned int) iid);
        if (GB_RET_FAILED(GbJsonObject_PutValue(canonical, canonicalKey, member)))
        {
            GbJsonValue_Delete(member);
            GbJsonObject_Delete(canonical);
            return NULL;
        }
    }

    *compact = hasCompactKey;
    return GbJsonValue_NewObject(canonical);
}

static GbJsonValue * GbCombinationValue_DecodeArray(const GbJsonArray *wire, bool *compact)
{
    GbJsonObject *canonical = NULL;
    uint32_t size = 0;
    uint32_t i = 0;

    canonical = GbJsonObject_New();
    if (canonical == NULL)
    {
        return NULL;
    }

    size = GbJsonArray_GetSize(wire);
    for (i = 0; i < size; ++i)
    {
        GbJsonValue *item = GbJsonArray_GetValue(wire, i);
        GbJsonObject *object = NULL;
        GbJsonNumber *piidNumber = NULL;
        GbJsonValue *value = NULL;
        GbJsonValue *member = NULL;
        uint16_t piid = 0;
        char canonicalKey[IID_KEY_LENGTH];

        if (item == NULL || item->type != GB_JSON_OBJECT)
        {
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        object = item->data.object;
        piidNumber = GbJsonObject_GetNumber(object, "piid");
        if (piidNumber == NULL || ! GbJsonNumber_IsInteger(piidNumber))
        {
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        piid = (uint16_t) GbJsonNumber_GetInteger(piidNumber);
        value = GbJsonObject_GetValue(object, "value");

        if (piid == 0 && value == NULL)
        {
            /* 与 Java 一致：piid/value 都取不到，说明这是普通属性值列表 */
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        member = (value != NULL) ? GbCombinationValue_DecodeMember(value) : GbJsonValue_NewNull();
        if (member == NULL)
        {
            GbJsonObject_Delete(canonical);
            return NULL;
        }

        gb_snprintf(canonicalKey, sizeof(canonicalKey), "%u", (unsigned int) piid);
        if (GB_RET_FAILED(GbJsonObject_PutValue(canonical, canonicalKey, member)))
        {
            GbJsonValue_Delete(member);
            GbJsonObject_Delete(canonical);
            return NULL;
        }
    }

    *compact = false;
    return GbJsonValue_NewObject(canonical);
}

GbJsonValue * GbCombinationValue_Decode(const GbJsonValue *wire, bool *compact)
{
    bool unusedCompact = false;

    GB_RETURN_VAL_IF_FAIL(wire, NULL);

    if (compact == NULL)
    {
        compact = &unusedCompact;
    }

    *compact = false;

    if (wire->type == GB_JSON_OBJECT)
    {
        return GbCombinationValue_DecodeObject(wire->data.object, compact);
    }

    if (wire->type == GB_JSON_ARRAY)
    {
        return GbCombinationValue_DecodeArray(wire->data.array, compact);
    }

    return NULL;
}

static GbJsonValue * GbCombinationValue_EncodeObject(const GbJsonObject *canonical, bool compact)
{
    uint32_t size = GbMap_GetSize(&canonical->data);
    uint32_t i = 0;

    if (compact)
    {
        GbJsonObject *object = GbJsonObject_New();
        if (object == NULL)
        {
            return NULL;
        }

        for (i = 0; i < size; ++i)
        {
            GbMapItem *item = GbMap_GetItemAt(&canonical->data, i);
            const char *key = NULL;
            GbJsonValue *member = NULL;
            uint16_t iid = 0;
            char compactKey[IID_KEY_LENGTH];

            if (item == NULL)
            {
                GbJsonObject_Delete(object);
                return NULL;
            }

            key = GbMapItem_GetKey(item);
            if (key == NULL || ! GbCombinationValue_ParseIid(key, &iid))
            {
                GbJsonObject_Delete(object);
                return NULL;
            }

            member = GbCombinationValue_EncodeMember((const GbJsonValue *) GbMapItem_GetValue(item), true);
            if (member == NULL)
            {
                GbJsonObject_Delete(object);
                return NULL;
            }

            gb_snprintf(compactKey, sizeof(compactKey), "#%u", (unsigned int) iid);
            if (GB_RET_FAILED(GbJsonObject_PutValue(object, compactKey, member)))
            {
                GbJsonValue_Delete(member);
                GbJsonObject_Delete(object);
                return NULL;
            }
        }

        return GbJsonValue_NewObject(object);
    }

    /* 标准形态：[{"piid": N, "value": V}, ...] */
    {
        GbJsonArray *array = GbJsonArray_New();
        if (array == NULL)
        {
            return NULL;
        }

        for (i = 0; i < size; ++i)
        {
            GbMapItem *item = GbMap_GetItemAt(&canonical->data, i);
            const char *key = NULL;
            GbJsonObject *entry = NULL;
            GbJsonValue *member = NULL;
            uint16_t iid = 0;

            if (item == NULL)
            {
                GbJsonArray_Delete(array);
                return NULL;
            }

            key = GbMapItem_GetKey(item);
            if (key == NULL || ! GbCombinationValue_ParseIid(key, &iid))
            {
                GbJsonArray_Delete(array);
                return NULL;
            }

            member = GbCombinationValue_EncodeMember((const GbJsonValue *) GbMapItem_GetValue(item), false);
            if (member == NULL)
            {
                GbJsonArray_Delete(array);
                return NULL;
            }

            entry = GbJsonObject_New();
            if (entry == NULL)
            {
                GbJsonValue_Delete(member);
                GbJsonArray_Delete(array);
                return NULL;
            }

            if (GB_RET_FAILED(GbJsonObject_PutInteger(entry, "piid", (int32_t) iid)))
            {
                GbJsonValue_Delete(member);
                GbJsonObject_Delete(entry);
                GbJsonArray_Delete(array);
                return NULL;
            }

            if (GB_RET_FAILED(GbJsonObject_PutValue(entry, "value", member)))
            {
                GbJsonValue_Delete(member);
                GbJsonObject_Delete(entry);
                GbJsonArray_Delete(array);
                return NULL;
            }

            if (GB_RET_FAILED(GbJsonArray_AddObject(array, entry)))
            {
                /* AddObject 失败时已消费 entry */
                GbJsonArray_Delete(array);
                return NULL;
            }
        }

        return GbJsonValue_NewArray(array);
    }
}

GbJsonValue * GbCombinationValue_Encode(const GbJsonValue *canonical, bool compact)
{
    GB_RETURN_VAL_IF_FAIL(canonical, NULL);

    if (canonical->type != GB_JSON_OBJECT)
    {
        return GbJsonValue_NewFrom(canonical);
    }

    return GbCombinationValue_EncodeObject(canonical->data.object, compact);
}
