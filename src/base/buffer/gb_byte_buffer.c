/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/buffer/gb_byte_buffer.h>
#include <gbcore/base/portable/gb_alloc.h>

GbRet GbByteBuffer_Construct(GbByteBuffer *buffer, size_t size)
{
    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    buffer->bytes = NULL;
    buffer->size = 0;
    buffer->offset = 0;
    buffer->length = 0;

    if (size > 0)
    {
        buffer->bytes = (uint8_t *)gb_calloc(size, sizeof(uint8_t));
        if (buffer->bytes == NULL)
        {
            return GB_BASE_RET_E_NO_MEMORY;
        }

        buffer->size = size;
    }

    return GB_BASE_RET_OK;
}

void GbByteBuffer_Dispose(GbByteBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    gb_free(buffer->bytes);
    buffer->bytes = NULL;
    buffer->size = 0;
    buffer->offset = 0;
    buffer->length = 0;
}

GbByteBuffer *GbByteBuffer_New(size_t size)
{
    GbByteBuffer *buffer = (GbByteBuffer *)gb_malloc(sizeof(GbByteBuffer));

    if (buffer == NULL)
    {
        return NULL;
    }

    if (GbByteBuffer_Construct(buffer, size) != GB_BASE_RET_OK)
    {
        gb_free(buffer);
        return NULL;
    }

    return buffer;
}

void GbByteBuffer_Delete(GbByteBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    GbByteBuffer_Dispose(buffer);
    gb_free(buffer);
}

void GbByteBuffer_Clear(GbByteBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->offset = 0;
    buffer->length = 0;
}

void GbByteBuffer_Compact(GbByteBuffer *buffer)
{
    size_t readable = 0;

    if (buffer == NULL)
    {
        return;
    }

    readable = GbByteBuffer_GetReadableSize(buffer);

    if (readable > 0 && buffer->offset > 0)
    {
        memmove(buffer->bytes, buffer->bytes + buffer->offset, readable);
    }

    buffer->offset = 0;
    buffer->length = readable;
}

uint8_t *GbByteBuffer_GetBytes(GbByteBuffer *buffer)
{
    return (buffer != NULL) ? buffer->bytes : NULL;
}

const uint8_t *GbByteBuffer_GetBytesConst(const GbByteBuffer *buffer)
{
    return (buffer != NULL) ? buffer->bytes : NULL;
}

size_t GbByteBuffer_GetSize(const GbByteBuffer *buffer)
{
    return (buffer != NULL) ? buffer->size : 0U;
}

size_t GbByteBuffer_GetLength(const GbByteBuffer *buffer)
{
    return (buffer != NULL) ? buffer->length : 0U;
}

size_t GbByteBuffer_GetOffset(const GbByteBuffer *buffer)
{
    return (buffer != NULL) ? buffer->offset : 0U;
}

size_t GbByteBuffer_GetReadableSize(const GbByteBuffer *buffer)
{
    if (buffer == NULL || buffer->length < buffer->offset)
    {
        return 0U;
    }

    return buffer->length - buffer->offset;
}

size_t GbByteBuffer_GetWritableSize(const GbByteBuffer *buffer)
{
    if (buffer == NULL || buffer->length > buffer->size)
    {
        return 0U;
    }

    return buffer->size - buffer->length;
}

bool GbByteBuffer_IsEmpty(const GbByteBuffer *buffer)
{
    return GbByteBuffer_GetReadableSize(buffer) == 0;
}

bool GbByteBuffer_IsFull(const GbByteBuffer *buffer)
{
    return GbByteBuffer_GetWritableSize(buffer) == 0;
}

bool GbByteBuffer_Put(GbByteBuffer *buffer, uint8_t value)
{
    return GbByteBuffer_Add(buffer, &value, 1U) == 1U;
}

size_t GbByteBuffer_Add(GbByteBuffer *buffer, const void *data, size_t length)
{
    size_t writable = 0;
    size_t count = 0;

    if (buffer == NULL || data == NULL || length == 0)
    {
        return 0U;
    }

    writable = GbByteBuffer_GetWritableSize(buffer);
    count = GB_MIN(length, writable);

    if (count > 0)
    {
        memcpy(buffer->bytes + buffer->length, data, count);
        buffer->length += count;
    }

    return count;
}

bool GbByteBuffer_Get(GbByteBuffer *buffer, uint8_t *value)
{
    if (buffer == NULL || value == NULL || GbByteBuffer_GetReadableSize(buffer) == 0)
    {
        return false;
    }

    *value = buffer->bytes[buffer->offset];
    ++buffer->offset;

    return true;
}

size_t GbByteBuffer_Read(GbByteBuffer *buffer, void *data, size_t max_length)
{
    size_t count = 0;

    if (buffer == NULL)
    {
        return 0U;
    }

    count = GbByteBuffer_Pick(buffer, data, max_length);
    buffer->offset += count; /* safe: Pick returned at most readable */

    return count;
}

size_t GbByteBuffer_Pick(const GbByteBuffer *buffer, void *data, size_t max_length)
{
    return GbByteBuffer_PickOffset(buffer, 0U, data, max_length);
}

size_t GbByteBuffer_PickOffset(const GbByteBuffer *buffer,
                             size_t offset,
                             void *data,
                             size_t max_length)
{
    size_t readable = 0;
    size_t count = 0;

    if (buffer == NULL || data == NULL || max_length == 0)
    {
        return 0U;
    }

    readable = GbByteBuffer_GetReadableSize(buffer);
    if (offset >= readable)
    {
        return 0U;
    }

    count = GB_MIN(max_length, readable - offset);
    memcpy(data, buffer->bytes + buffer->offset + offset, count);

    return count;
}
