/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/portable/gb_alloc.h>

static void json_array_delete_value(void *data, void *context)
{
    GB_UNUSED(context);
    GbJsonValue_Delete((GbJsonValue *)data);
}

GbRet GbJsonArray_Construct(GbJsonArray *array)
{
    if (array == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    GbList_Construct(&array->values);
    GbList_SetDeleteListener(&array->values, json_array_delete_value, NULL);

    return GB_BASE_RET_OK;
}

void GbJsonArray_Dispose(GbJsonArray *array)
{
    if (array == NULL)
    {
        return;
    }

    GbList_Dispose(&array->values);
}

GbJsonArray *GbJsonArray_New(void)
{
    GbJsonArray *array = (GbJsonArray *)gb_malloc(sizeof(GbJsonArray));

    if (array == NULL)
    {
        return NULL;
    }

    if (GbJsonArray_Construct(array) != GB_BASE_RET_OK)
    {
        gb_free(array);
        return NULL;
    }

    return array;
}

GbJsonArray *GbJsonArray_NewFrom(const GbJsonArray *other)
{
    GbJsonArray *array = NULL;
    const GbListNode *node = NULL;

    if (other == NULL)
    {
        return NULL;
    }

    array = GbJsonArray_New();
    if (array == NULL)
    {
        return NULL;
    }

    for (node = other->values.first; node != NULL; node = node->next)
    {
        GbJsonValue *copy = GbJsonValue_NewFrom((const GbJsonValue *)node->data);

        if (copy == NULL || GbJsonArray_AddValue(array, copy) != GB_BASE_RET_OK)
        {
            GbJsonValue_Delete(copy);
            GbJsonArray_Delete(array);
            return NULL;
        }
    }

    return array;
}

void GbJsonArray_Delete(GbJsonArray *array)
{
    if (array == NULL)
    {
        return;
    }

    GbJsonArray_Dispose(array);
    gb_free(array);
}

GbRet GbJsonArray_CopyInto(GbJsonArray *dst, const GbJsonArray *src)
{
    const GbListNode *node = NULL;

    if (dst == NULL || src == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }
    if (dst == src)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    /* Release any previous content of dst, keeping its delete listener. */
    GbJsonArray_Clean(dst);

    for (node = src->values.first; node != NULL; node = node->next)
    {
        GbJsonValue *copy = GbJsonValue_NewFrom((const GbJsonValue *)node->data);

        if (copy == NULL)
        {
            return GB_BASE_RET_E_NO_MEMORY;
        }
        if (GbList_AddTail(&dst->values, copy) == NULL)
        {
            GbJsonValue_Delete(copy);
            return GB_BASE_RET_E_NO_MEMORY;
        }
    }

    return GB_BASE_RET_OK;
}

GbRet GbJsonArray_AddValue(GbJsonArray *array, GbJsonValue *value)
{
    if (array == NULL || value == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    if (value->type == GB_JSON_UNDEFINED)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    if (GbList_AddTail(&array->values, value) == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    return GB_BASE_RET_OK;
}

/*
 * 加入一个由本函数创建的 GbJsonValue：AddValue 成功时所有权转移给 array；
 * 失败时（例如链表节点分配失败、array 为 NULL）由本函数释放，避免泄漏，
 * 也与 GbJsonValue_NewObject/NewArray 创建失败即释放入参的约定保持一致。
 */
static GbRet json_array_add_created(GbJsonArray *array, GbJsonValue *value)
{
    GbRet ret = GbJsonArray_AddValue(array, value);

    if (ret != GB_BASE_RET_OK && value != NULL)
    {
        GbJsonValue_Delete(value);
    }

    return ret;
}

GbRet GbJsonArray_AddString(GbJsonArray *array, const char *value)
{
    return json_array_add_created(array, GbJsonValue_NewString(value));
}

GbRet GbJsonArray_AddInteger(GbJsonArray *array, int32_t value)
{
    return json_array_add_created(array, GbJsonValue_NewInteger(value));
}

GbRet GbJsonArray_AddFloat(GbJsonArray *array, double value)
{
    return json_array_add_created(array, GbJsonValue_NewFloat(value));
}

GbRet GbJsonArray_AddBoolean(GbJsonArray *array, bool value)
{
    return json_array_add_created(array, GbJsonValue_NewBoolean(value));
}

GbRet GbJsonArray_AddNull(GbJsonArray *array)
{
    return json_array_add_created(array, GbJsonValue_NewNull());
}

GbRet GbJsonArray_AddNumber(GbJsonArray *array, GbJsonNumber *value)
{
    return json_array_add_created(array, GbJsonValue_NewNumber(value));
}

GbRet GbJsonArray_AddObject(GbJsonArray *array, GbJsonObject *value)
{
    return json_array_add_created(array, GbJsonValue_NewObject(value));
}

GbRet GbJsonArray_AddArray(GbJsonArray *array, GbJsonArray *value)
{
    return json_array_add_created(array, GbJsonValue_NewArray(value));
}

uint32_t GbJsonArray_GetSize(const GbJsonArray *array)
{
    return (array != NULL) ? GbList_GetSize(&array->values) : 0U;
}

bool GbJsonArray_IsEmpty(const GbJsonArray *array)
{
    return (array == NULL) || GbList_IsEmpty(&array->values);
}

GbJsonValue *GbJsonArray_GetValue(const GbJsonArray *array, uint32_t index)
{
    if (array == NULL)
    {
        return NULL;
    }

    return (GbJsonValue *)GbList_GetAt(&array->values, index);
}

GbJsonString *GbJsonArray_GetString(const GbJsonArray *array, uint32_t index)
{
    GbJsonValue *value = GbJsonArray_GetValue(array, index);

    return (value != NULL && value->type == GB_JSON_STRING) ? value->data.string : NULL;
}

GbJsonNumber *GbJsonArray_GetNumber(const GbJsonArray *array, uint32_t index)
{
    GbJsonValue *value = GbJsonArray_GetValue(array, index);

    return (value != NULL && value->type == GB_JSON_NUMBER) ? value->data.number : NULL;
}

GbJsonObject *GbJsonArray_GetObject(const GbJsonArray *array, uint32_t index)
{
    GbJsonValue *value = GbJsonArray_GetValue(array, index);

    return (value != NULL && value->type == GB_JSON_OBJECT) ? value->data.object : NULL;
}

GbJsonArray *GbJsonArray_GetArray(const GbJsonArray *array, uint32_t index)
{
    GbJsonValue *value = GbJsonArray_GetValue(array, index);

    return (value != NULL && value->type == GB_JSON_ARRAY) ? value->data.array : NULL;
}

GbJsonBoolean *GbJsonArray_GetBoolean(const GbJsonArray *array, uint32_t index)
{
    GbJsonValue *value = GbJsonArray_GetValue(array, index);

    return (value != NULL && value->type == GB_JSON_BOOLEAN) ? value->data.boolean : NULL;
}

void GbJsonArray_Clean(GbJsonArray *array)
{
    if (array == NULL)
    {
        return;
    }

    GbList_RemoveAll(&array->values);
}

bool GbJsonArray_CheckValuesType(const GbJsonArray *array, GbJsonValueType type)
{
    const GbListNode *node = NULL;

    if (array == NULL)
    {
        return false;
    }

    for (node = array->values.first; node != NULL; node = node->next)
    {
        const GbJsonValue *value = (const GbJsonValue *)node->data;

        if (value == NULL || value->type != type)
        {
            return false;
        }
    }

    return true;
}

bool GbJsonArray_Equals(const GbJsonArray *array, const GbJsonArray *other)
{
    uint32_t size = 0;
    uint32_t i = 0;

    if (array == other)
    {
        return true;
    }

    if (array == NULL || other == NULL)
    {
        return false;
    }

    size = GbJsonArray_GetSize(array);
    if (size != GbJsonArray_GetSize(other))
    {
        return false;
    }

    for (i = 0; i < size; ++i)
    {
        if (!GbJsonValue_Equals(GbJsonArray_GetValue(array, i), GbJsonArray_GetValue(other, i)))
        {
            return false;
        }
    }

    return true;
}
