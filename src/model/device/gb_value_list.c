/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_boolean.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/string/gb_str_equal.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/model/device/gb_value_list.h>

static void _OnValueDelete(void *data, void *ctx)
{
    GbValueListEntry *entry = (GbValueListEntry *)data;
    (void)ctx;
    if (entry == NULL) return;
    if (entry->value != NULL) GbJsonValue_Delete(entry->value);
    if (entry->description != NULL) gb_free(entry->description);
    gb_free(entry);
}

static GbRet GbValueList_Construct(GbValueList *thiz, GbJsonArray *array)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do
    {
        GbList_Construct(&thiz->list);
        GbList_SetDeleteListener(&thiz->list, _OnValueDelete, thiz);

        if (array != NULL)
        {
            for (uint32_t i = 0; i < array->values.size; ++i)
            {
                GbJsonValue *value = NULL;
                GbJsonValue *object = (GbJsonValue *)GbList_GetAt(&array->values, i);
                GbJsonValue *bitValue = NULL;
                GbJsonValue *newValue = NULL;
                const char *description = NULL;
                bool isBit = false;
                uint32_t bit = 0;

                if (object == NULL || object->type != GB_JSON_OBJECT)
                {
                    ret = GB_BASE_RET_E_PARAM_INVALID;
                    break;
                }

                value = GbJsonObject_GetValue(object->data.object, "value");
                bitValue = GbJsonObject_GetValue(object->data.object, "bit");
                if (value == NULL)
                {
                    value = bitValue;
                    if (bitValue != NULL && bitValue->type == GB_JSON_NUMBER &&
                        bitValue->data.number->type == GB_JSON_NUMBER_INTEGER)
                    {
                        int32_t raw = bitValue->data.number->value.intValue;
                        if (raw >= 0)
                        {
                            isBit = true;
                            bit = (uint32_t)raw;
                        }
                    }
                }
                if (value == NULL)
                {
                    ret = GB_BASE_RET_E_PARAM_INVALID;
                    break;
                }

                GbJsonValue *desc = GbJsonObject_GetValue(object->data.object, "description");
                if (desc != NULL && desc->type == GB_JSON_STRING && desc->data.string != NULL)
                {
                    description = desc->data.string->value;
                }

                newValue = GbJsonValue_NewFrom(value);
                if (newValue == NULL)
                {
                    ret = GB_BASE_RET_E_OUT_OF_MEMORY;
                    break;
                }

                GbRet putRet = GbValueList_PutEx(thiz, newValue, description, isBit, bit);
                GbJsonValue_Delete(newValue);
                if (GB_RET_FAILED(putRet))
                {
                    ret = putRet;
                    break;
                }
            }
        }
    } while (false);

    return ret;
}

static void GbValueList_Dispose(GbValueList *thiz)
{
    GB_RETURN_IF_FAIL(thiz);
    GbList_Dispose(&thiz->list);
}

GbValueList* GbValueList_New(void)
{
    GbValueList *thiz = NULL;

    do
    {
        thiz = (GbValueList *)gb_malloc(sizeof(GbValueList));
        if (thiz == NULL)
        {
            GB_BASE_LOG_ERROR("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbValueList_Construct(thiz, NULL)))
        {
            GbValueList_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbValueList* GbValueList_NewFrom(GbJsonArray *array)
{
    GbValueList *thiz = NULL;

    do
    {
        thiz = (GbValueList *)gb_malloc(sizeof(GbValueList));
        if (thiz == NULL)
        {
            GB_BASE_LOG_ERROR("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbValueList_Construct(thiz, array)))
        {
            GbValueList_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbValueList_Delete(GbValueList *thiz)
{
    GB_RETURN_IF_FAIL(thiz);
    GbValueList_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbValueList_PutEx(GbValueList *thiz, GbJsonValue *value,
                        const char *description, bool isBit, uint32_t bit)
{
    GbValueListEntry *entry = NULL;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(value, GB_BASE_RET_E_NULL_PTR);

    entry = (GbValueListEntry *)gb_calloc(1, sizeof(GbValueListEntry));
    if (entry == NULL) return GB_BASE_RET_E_NO_MEMORY;
    entry->value = GbJsonValue_NewFrom(value);
    if (entry->value == NULL)
    {
        gb_free(entry);
        return GB_BASE_RET_E_NO_MEMORY;
    }
    if (description != NULL && description[0] != '\0')
    {
        entry->description = gb_strdup(description);
        if (entry->description == NULL)
        {
            GbJsonValue_Delete(entry->value);
            gb_free(entry);
            return GB_BASE_RET_E_NO_MEMORY;
        }
    }
    entry->isBit = isBit;
    entry->bit = bit;
    if (GbList_AddTail(&thiz->list, entry) == NULL)
    {
        _OnValueDelete(entry, thiz);
        return GB_BASE_RET_E_NO_MEMORY;
    }
    return GB_BASE_RET_OK;
}

GbRet GbValueList_Put(GbValueList *thiz, GbJsonValue *value)
{
    return GbValueList_PutEx(thiz, value, NULL, false, 0);
}

uint32_t GbValueList_GetSize(const GbValueList *thiz)
{
    return thiz ? thiz->list.size : 0;
}

const GbValueListEntry *GbValueList_GetAt(const GbValueList *thiz, uint32_t index)
{
    if (thiz == NULL || index >= thiz->list.size) return NULL;
    return (const GbValueListEntry *)GbList_GetAt(&thiz->list, index);
}

static bool GbValueList_CheckIntegerValue(GbValueList *thiz, GbJsonNumber *number)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(number, false);

    if (number->type != GB_JSON_NUMBER_INTEGER) return false;

    for (uint32_t i = 0; i < thiz->list.size; ++i)
    {
        const GbValueListEntry *e = (const GbValueListEntry *)GbList_GetAt(&thiz->list, i);
        GbJsonValue *v = e ? e->value : NULL;
        if (v == NULL) continue;
        if (v->type == GB_JSON_NUMBER && v->data.number->type == GB_JSON_NUMBER_INTEGER &&
            v->data.number->value.intValue == number->value.intValue)
        {
            return true;
        }
        if (v->type == GB_JSON_BOOLEAN)
        {
            int32_t booleanValue = GbJsonBoolean_GetValue(v->data.boolean) ? 1 : 0;
            if (number->value.intValue == booleanValue) return true;
        }
    }
    return false;
}

static bool GbValueList_CheckBooleanValue(GbValueList *thiz, GbJsonBoolean *boolean)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(boolean, false);

    for (uint32_t i = 0; i < thiz->list.size; ++i)
    {
        const GbValueListEntry *e = (const GbValueListEntry *)GbList_GetAt(&thiz->list, i);
        GbJsonValue *v = e ? e->value : NULL;
        if (v == NULL) continue;
        if (v->type == GB_JSON_BOOLEAN && GbJsonBoolean_Equals(v->data.boolean, boolean))
            return true;
        if (v->type == GB_JSON_NUMBER && v->data.number->type == GB_JSON_NUMBER_INTEGER)
        {
            int32_t booleanValue = GbJsonBoolean_GetValue(boolean) ? 1 : 0;
            if (v->data.number->value.intValue == booleanValue) return true;
        }
    }
    return false;
}

static bool GbValueList_CheckStringValue(GbValueList *thiz, GbJsonString *string)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(string, false);

    for (uint32_t i = 0; i < thiz->list.size; ++i)
    {
        const GbValueListEntry *e = (const GbValueListEntry *)GbList_GetAt(&thiz->list, i);
        GbJsonValue *v = e ? e->value : NULL;
        if (v == NULL || v->type != GB_JSON_STRING || v->data.string == NULL) continue;
        if (gb_str_equal(v->data.string->value, string->value, true)) return true;
    }
    return false;
}

bool GbValueList_CheckBitmapValue(GbValueList *thiz, GbJsonValue *value)
{
    uint64_t raw = 0;
    uint64_t defined = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(value, false);

    if (value->type != GB_JSON_NUMBER || value->data.number->type != GB_JSON_NUMBER_INTEGER)
        return false;

    raw = (uint64_t)(uint32_t)value->data.number->value.intValue;

    for (uint32_t i = 0; i < thiz->list.size; ++i)
    {
        const GbValueListEntry *e = (const GbValueListEntry *)GbList_GetAt(&thiz->list, i);
        GbJsonValue *v = e ? e->value : NULL;
        if (v == NULL || v->type != GB_JSON_NUMBER ||
            v->data.number->type != GB_JSON_NUMBER_INTEGER) continue;
        int64_t bit = e->isBit ? (int64_t)e->bit : (int64_t)v->data.number->value.intValue;
        if (bit >= 0 && bit < 64) defined |= (1ULL << bit);
    }

    return (raw & ~defined) == 0;
}

bool GbValueList_CheckValue(GbValueList *thiz, GbJsonValue *value)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(value, false);

    switch (value->type)
    {
        case GB_JSON_NUMBER:
            return GbValueList_CheckIntegerValue(thiz, value->data.number);
        case GB_JSON_STRING:
            return GbValueList_CheckStringValue(thiz, value->data.string);
        case GB_JSON_BOOLEAN:
            return GbValueList_CheckBooleanValue(thiz, value->data.boolean);
        default:
            return false;
    }
}
