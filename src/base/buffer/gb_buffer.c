/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/buffer/gb_buffer.h>
#include <gbcore/base/portable/gb_alloc.h>

#define GB_BASE_BUFFER_MIN_CAPACITY 16U

static GbRet buffer_grow(GbBuffer *buffer, size_t needed)
{
    size_t capacity = buffer->capacity;
    uint8_t *bytes = NULL;

    if (needed <= capacity)
    {
        return GB_BASE_RET_OK;
    }

    if (capacity == 0)
    {
        capacity = GB_BASE_BUFFER_MIN_CAPACITY;
    }

    while (capacity < needed)
    {
        if (capacity > (SIZE_MAX / 2U))
        {
            capacity = needed;
            break;
        }

        capacity *= 2U;
    }

    /* +1: the storage is always NUL terminated. */
    bytes = (uint8_t *)gb_realloc(buffer->bytes, capacity + 1U);
    if (bytes == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    buffer->bytes = bytes;
    buffer->capacity = capacity;
    buffer->bytes[buffer->length] = '\0';

    return GB_BASE_RET_OK;
}

GbRet GbBuffer_Construct(GbBuffer *buffer, size_t capacity)
{
    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    buffer->bytes = NULL;
    buffer->length = 0;
    buffer->capacity = 0;

    if (capacity > 0)
    {
        return buffer_grow(buffer, capacity);
    }

    return GB_BASE_RET_OK;
}

void GbBuffer_Dispose(GbBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    gb_free(buffer->bytes);
    buffer->bytes = NULL;
    buffer->length = 0;
    buffer->capacity = 0;
}

GbBuffer *GbBuffer_New(size_t capacity)
{
    GbBuffer *buffer = (GbBuffer *)gb_malloc(sizeof(GbBuffer));

    if (buffer == NULL)
    {
        return NULL;
    }

    if (GbBuffer_Construct(buffer, capacity) != GB_BASE_RET_OK)
    {
        gb_free(buffer);
        return NULL;
    }

    return buffer;
}

void GbBuffer_Delete(GbBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    GbBuffer_Dispose(buffer);
    gb_free(buffer);
}

uint8_t *GbBuffer_GetBytes(GbBuffer *buffer)
{
    return (buffer != NULL) ? buffer->bytes : NULL;
}

const uint8_t *GbBuffer_GetBytesConst(const GbBuffer *buffer)
{
    return (buffer != NULL) ? buffer->bytes : NULL;
}

size_t GbBuffer_GetLength(const GbBuffer *buffer)
{
    return (buffer != NULL) ? buffer->length : 0U;
}

size_t GbBuffer_GetCapacity(const GbBuffer *buffer)
{
    return (buffer != NULL) ? buffer->capacity : 0U;
}

bool GbBuffer_IsEmpty(const GbBuffer *buffer)
{
    return (buffer == NULL) || (buffer->length == 0);
}

GbRet GbBuffer_Reserve(GbBuffer *buffer, size_t capacity)
{
    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    return buffer_grow(buffer, capacity);
}

GbRet GbBuffer_SetLength(GbBuffer *buffer, size_t length)
{
    size_t old_length = 0;
    GbRet ret = GB_BASE_RET_OK;

    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    ret = buffer_grow(buffer, length);
    if (ret != GB_BASE_RET_OK)
    {
        return ret;
    }

    old_length = buffer->length;
    buffer->length = length;

    if (length > old_length && buffer->bytes != NULL)
    {
        memset(buffer->bytes + old_length, 0, length - old_length);
    }

    if (buffer->bytes != NULL)
    {
        buffer->bytes[length] = '\0';
    }

    return GB_BASE_RET_OK;
}

GbRet GbBuffer_Append(GbBuffer *buffer, const void *data, size_t length)
{
    GbRet ret = GB_BASE_RET_OK;

    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    if (data == NULL && length > 0)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    if (length == 0)
    {
        return GB_BASE_RET_OK;
    }

    ret = buffer_grow(buffer, buffer->length + length);
    if (ret != GB_BASE_RET_OK)
    {
        return ret;
    }

    memcpy(buffer->bytes + buffer->length, data, length);
    buffer->length += length;
    buffer->bytes[buffer->length] = '\0';

    return GB_BASE_RET_OK;
}

GbRet GbBuffer_AppendByte(GbBuffer *buffer, uint8_t value)
{
    return GbBuffer_Append(buffer, &value, 1U);
}

GbRet GbBuffer_AppendString(GbBuffer *buffer, const char *string)
{
    if (string == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    return GbBuffer_Append(buffer, string, strlen(string));
}

void GbBuffer_Clear(GbBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->length = 0;

    if (buffer->bytes != NULL)
    {
        buffer->bytes[0] = '\0';
    }
}

void GbBuffer_Release(GbBuffer *buffer)
{
    GbBuffer_Dispose(buffer);
}
