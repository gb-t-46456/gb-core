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
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/base/container/gb_map.h>
#include <gbcore/base/portable/gb_snprintf.h>
#include <gbcore/model/operation/gb_argument_operation.h>

#define IID_KEY_LENGTH 16

GbArgumentOperation * GbArgumentOperation_New(uint16_t piid)
{
    GbArgumentOperation *thiz = NULL;

    do
    {
        thiz = (GbArgumentOperation *) gb_malloc(sizeof(GbArgumentOperation));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbArgumentOperation_Construct(thiz, piid)))
        {
            GbArgumentOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbArgumentOperation_Delete(GbArgumentOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbArgumentOperation_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbArgumentOperation_Construct(GbArgumentOperation *thiz, uint16_t piid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    memset(thiz, 0, sizeof(GbArgumentOperation));
    thiz->piid = piid;

    return GbJsonArray_Construct(&thiz->values);
}

void GbArgumentOperation_Dispose(GbArgumentOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbJsonArray_Dispose(&thiz->values);
}

GbRet GbArgumentOperation_Copy(GbArgumentOperation *dst, const GbArgumentOperation *src)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(dst, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(src, GB_BASE_RET_E_NULL_PTR);

    do
    {
        if (dst == src)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        dst->piid = src->piid;

        ret = GbJsonArray_CopyInto(&dst->values, &src->values);
        if (GB_RET_FAILED(ret))
        {
            break;
        }
    } while (false);

    return ret;
}

GbArgumentOperation * GbArgumentOperation_CopyFrom(const GbArgumentOperation *other)
{
    GbArgumentOperation *thiz = NULL;

    GB_RETURN_VAL_IF_FAIL(other, NULL);

    do
    {
        thiz = GbArgumentOperation_New(other->piid);
        if (thiz == NULL)
        {
            break;
        }

        if (GB_RET_FAILED(GbArgumentOperation_Copy(thiz, other)))
        {
            GbArgumentOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbRet GbArgumentOperation_AddValue(GbArgumentOperation *thiz, const GbJsonValue *value)
{
    GbJsonValue *copy = NULL;
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(value, GB_BASE_RET_E_NULL_PTR);

    do
    {
        copy = GbJsonValue_NewFrom(value);
        if (copy == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        ret = GbJsonArray_AddValue(&thiz->values, copy);
        if (GB_RET_FAILED(ret))
        {
            GbJsonValue_Delete(copy);
            break;
        }
    } while (false);

    return ret;
}

static void OnArgumentOperationDelete(void *data, void *context)
{
    (void) context;

    GbArgumentOperation_Delete((GbArgumentOperation *) data);
}

static GbRet GbArgumentOperation_DecodeArrayItem(const GbJsonValue *item, GbList *out)
{
    GbArgumentOperation *operation = NULL;
    GbJsonNumber *piidNumber = NULL;
    GbJsonArray *values = NULL;
    uint16_t piid = 0;
    GbRet ret = GB_BASE_RET_OK;

    if (item == NULL)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    if (item->type == GB_JSON_NUMBER)
    {
        piidNumber = item->data.number;
        if (! GbJsonNumber_IsInteger(piidNumber))
        {
            return GB_BASE_RET_E_PARAM_INVALID;
        }

        operation = GbArgumentOperation_New((uint16_t) GbJsonNumber_GetInteger(piidNumber));
        if (operation == NULL)
        {
            return GB_BASE_RET_E_NO_MEMORY;
        }

        if (GbList_AddTail(out, operation) == NULL)
        {
            GbArgumentOperation_Delete(operation);
            return GB_BASE_RET_E_NO_MEMORY;
        }

        return GB_BASE_RET_OK;
    }

    if (item->type != GB_JSON_OBJECT)
    {
        /* 与 Java 一致：忽略无法识别的元素 */
        return GB_BASE_RET_OK;
    }

    piidNumber = GbJsonObject_GetNumber(item->data.object, "piid");
    if (piidNumber == NULL || ! GbJsonNumber_IsInteger(piidNumber))
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    piid = (uint16_t) GbJsonNumber_GetInteger(piidNumber);
    operation = GbArgumentOperation_New(piid);
    if (operation == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    do
    {
        values = GbJsonObject_GetArray(item->data.object, "values");
        if (values != NULL)
        {
            ret = GbJsonArray_CopyInto(&operation->values, values);
            if (GB_RET_FAILED(ret))
            {
                break;
            }
        }

        if (GbList_AddTail(out, operation) == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        operation = NULL;
    } while (false);

    GbArgumentOperation_Delete(operation);

    return ret;
}

static GbRet GbArgumentOperation_DecodeCompactItem(const char *key, const GbJsonValue *value, GbList *out)
{
    GbArgumentOperation *operation = NULL;
    char *end = NULL;
    long piid = 0;
    GbRet ret = GB_BASE_RET_OK;

    if (key == NULL || key[0] != '#')
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    piid = strtol(key + 1, &end, 10);
    if (end == NULL || *end != '\0' || piid < 0 || piid > 65535)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    if (value == NULL || value->type != GB_JSON_ARRAY)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    operation = GbArgumentOperation_New((uint16_t) piid);
    if (operation == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    ret = GbJsonArray_CopyInto(&operation->values, value->data.array);
    if (GB_RET_FAILED(ret))
    {
        GbArgumentOperation_Delete(operation);
        return ret;
    }

    if (GbList_AddTail(out, operation) == NULL)
    {
        GbArgumentOperation_Delete(operation);
        return GB_BASE_RET_E_NO_MEMORY;
    }

    return GB_BASE_RET_OK;
}

GbRet GbArgumentOperations_Decode(const GbJsonValue *wire, GbList *out, bool *compact)
{
    GbRet ret = GB_BASE_RET_OK;
    bool unusedCompact = false;

    GB_RETURN_VAL_IF_FAIL(wire, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(out, GB_BASE_RET_E_NULL_PTR);

    if (compact == NULL)
    {
        compact = &unusedCompact;
    }

    *compact = false;

    if (wire->type == GB_JSON_ARRAY)
    {
        uint32_t size = GbJsonArray_GetSize(wire->data.array);
        uint32_t i = 0;

        for (i = 0; i < size; ++i)
        {
            GbJsonValue *item = GbJsonArray_GetValue(wire->data.array, i);

            ret = GbArgumentOperation_DecodeArrayItem(item, out);
            if (GB_RET_FAILED(ret))
            {
                break;
            }
        }

        return ret;
    }

    if (wire->type == GB_JSON_OBJECT)
    {
        GbMap *map = &wire->data.object->data;
        uint32_t size = GbMap_GetSize(map);
        uint32_t i = 0;

        for (i = 0; i < size; ++i)
        {
            GbMapItem *item = GbMap_GetItemAt(map, i);

            if (item == NULL)
            {
                return GB_BASE_RET_E_PARAM_INVALID;
            }

            ret = GbArgumentOperation_DecodeCompactItem(GbMapItem_GetKey(item),
                                                     (const GbJsonValue *) GbMapItem_GetValue(item),
                                                     out);
            if (GB_RET_FAILED(ret))
            {
                break;
            }
        }

        *compact = true;
        return ret;
    }

    return GB_BASE_RET_E_PARAM_INVALID;
}

GbJsonValue * GbArgumentOperations_Encode(const GbList *operations, bool compact)
{
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(operations, NULL);

    size = GbList_GetSize(operations);

    if (compact)
    {
        GbJsonObject *object = GbJsonObject_New();
        if (object == NULL)
        {
            return NULL;
        }

        for (i = 0; i < size; ++i)
        {
            GbArgumentOperation *operation = (GbArgumentOperation *) GbList_GetAt(operations, i);
            GbJsonArray *values = NULL;
            GbJsonValue *wireValues = NULL;
            char key[IID_KEY_LENGTH];

            if (operation == NULL)
            {
                GbJsonObject_Delete(object);
                return NULL;
            }

            values = GbJsonArray_NewFrom(&operation->values);
            if (values == NULL)
            {
                GbJsonObject_Delete(object);
                return NULL;
            }

            wireValues = GbJsonValue_NewArray(values);
            if (wireValues == NULL)
            {
                /* NewArray 失败时已释放 values */
                GbJsonObject_Delete(object);
                return NULL;
            }

            gb_snprintf(key, sizeof(key), "#%u", (unsigned int) operation->piid);
            if (GB_RET_FAILED(GbJsonObject_PutValue(object, key, wireValues)))
            {
                GbJsonValue_Delete(wireValues);
                GbJsonObject_Delete(object);
                return NULL;
            }
        }

        return GbJsonValue_NewObject(object);
    }

    {
        GbJsonArray *array = GbJsonArray_New();
        if (array == NULL)
        {
            return NULL;
        }

        for (i = 0; i < size; ++i)
        {
            GbArgumentOperation *operation = (GbArgumentOperation *) GbList_GetAt(operations, i);
            GbJsonObject *entry = NULL;
            GbJsonArray *values = NULL;
            GbJsonValue *wireValues = NULL;

            if (operation == NULL)
            {
                GbJsonArray_Delete(array);
                return NULL;
            }

            entry = GbJsonObject_New();
            if (entry == NULL)
            {
                GbJsonArray_Delete(array);
                return NULL;
            }

            if (GB_RET_FAILED(GbJsonObject_PutInteger(entry, "piid", (int32_t) operation->piid)))
            {
                GbJsonObject_Delete(entry);
                GbJsonArray_Delete(array);
                return NULL;
            }

            values = GbJsonArray_NewFrom(&operation->values);
            if (values == NULL)
            {
                GbJsonObject_Delete(entry);
                GbJsonArray_Delete(array);
                return NULL;
            }

            wireValues = GbJsonValue_NewArray(values);
            if (wireValues == NULL)
            {
                /* NewArray 失败时已释放 values */
                GbJsonObject_Delete(entry);
                GbJsonArray_Delete(array);
                return NULL;
            }

            if (GB_RET_FAILED(GbJsonObject_PutValue(entry, "values", wireValues)))
            {
                GbJsonValue_Delete(wireValues);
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

GbRet GbArgumentOperations_SetDeleteListener(GbList *operations)
{
    GB_RETURN_VAL_IF_FAIL(operations, GB_BASE_RET_E_NULL_PTR);

    GbList_SetDeleteListener(operations, OnArgumentOperationDelete, NULL);

    return GB_BASE_RET_OK;
}
