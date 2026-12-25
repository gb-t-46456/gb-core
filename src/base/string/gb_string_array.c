/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/string/gb_string_array.h>
#include <gbcore/base/portable/gb_alloc.h>

static void string_array_delete_value(void *data, void *context)
{
    GB_UNUSED(context);
    gb_free(data);
}

GbRet GbStringArray_Construct(GbStringArray *array)
{
    if (array == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    GbList_Construct(&array->values);
    GbList_SetDeleteListener(&array->values, string_array_delete_value, NULL);

    return GB_BASE_RET_OK;
}

void GbStringArray_Dispose(GbStringArray *array)
{
    if (array == NULL)
    {
        return;
    }

    GbList_Dispose(&array->values);
    memset(array, 0, sizeof(GbStringArray));
}

GbStringArray *GbStringArray_New(void)
{
    GbStringArray *array = (GbStringArray *)gb_malloc(sizeof(GbStringArray));

    if (array == NULL)
    {
        return NULL;
    }

    if (GbStringArray_Construct(array) != GB_BASE_RET_OK)
    {
        gb_free(array);
        return NULL;
    }

    return array;
}

void GbStringArray_Delete(GbStringArray *array)
{
    if (array == NULL)
    {
        return;
    }

    GbStringArray_Dispose(array);
    gb_free(array);
}

GbListNode *GbStringArray_Add(GbStringArray *array, const char *value)
{
    char *copy = NULL;
    GbListNode *node = NULL;

    if (array == NULL || value == NULL)
    {
        return NULL;
    }

    copy = gb_strdup(value);
    if (copy == NULL)
    {
        return NULL;
    }

    node = GbList_AddTail(&array->values, copy);
    if (node == NULL)
    {
        gb_free(copy);
    }

    return node;
}

static GbRet string_array_parse(GbStringArray *array,
                                       const char *string,
                                       const char *separator)
{
    size_t separator_length = strlen(separator);
    const char *cursor = string;

    while (true)
    {
        const char *next = strstr(cursor, separator);
        size_t length = (next != NULL) ? (size_t)(next - cursor) : strlen(cursor);
        char *value = (char *)gb_malloc(length + 1U);

        if (value == NULL)
        {
            return GB_BASE_RET_E_NO_MEMORY;
        }

        memcpy(value, cursor, length);
        value[length] = '\0';

        if (GbList_AddTail(&array->values, value) == NULL)
        {
            gb_free(value);
            return GB_BASE_RET_E_NO_MEMORY;
        }

        if (next == NULL)
        {
            break;
        }

        cursor = next + separator_length;
    }

    return GB_BASE_RET_OK;
}

GbStringArray *GbStringArray_NewString(const char *string, const char *separator)
{
    GbStringArray *array = NULL;

    if (string == NULL || separator == NULL || separator[0] == '\0')
    {
        return NULL;
    }

    array = GbStringArray_New();
    if (array == NULL)
    {
        return NULL;
    }

    if (string_array_parse(array, string, separator) != GB_BASE_RET_OK)
    {
        GbStringArray_Delete(array);
        return NULL;
    }

    return array;
}

uint32_t GbStringArray_GetSize(const GbStringArray *array)
{
    return (array != NULL) ? array->values.size : 0U;
}

const char *GbStringArray_GetAt(const GbStringArray *array, uint32_t index)
{
    if (array == NULL)
    {
        return NULL;
    }

    return (const char *)GbList_GetAt(&array->values, index);
}
