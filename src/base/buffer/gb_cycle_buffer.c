/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/buffer/gb_cycle_buffer.h>
#include <gbcore/base/portable/gb_alloc.h>

GbRet GbCycleBuffer_Construct(GbCycleBuffer *buffer, size_t size)
{
    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    buffer->bytes = NULL;
    buffer->size = 0;
    buffer->length = 0;
    buffer->read_index = 0;
    buffer->write_index = 0;

    if (size == 0)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    buffer->bytes = (uint8_t *)gb_calloc(size, sizeof(uint8_t));
    if (buffer->bytes == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    buffer->size = size;
    return GB_BASE_RET_OK;
}

void GbCycleBuffer_Dispose(GbCycleBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    gb_free(buffer->bytes);
    buffer->bytes = NULL;
    buffer->size = 0;
    buffer->length = 0;
    buffer->read_index = 0;
    buffer->write_index = 0;
}

GbCycleBuffer *GbCycleBuffer_New(size_t size)
{
    GbCycleBuffer *buffer = (GbCycleBuffer *)gb_malloc(sizeof(GbCycleBuffer));

    if (buffer == NULL)
    {
        return NULL;
    }

    if (GbCycleBuffer_Construct(buffer, size) != GB_BASE_RET_OK)
    {
        gb_free(buffer);
        return NULL;
    }

    return buffer;
}

void GbCycleBuffer_Delete(GbCycleBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    GbCycleBuffer_Dispose(buffer);
    gb_free(buffer);
}

void GbCycleBuffer_Reset(GbCycleBuffer *buffer)
{
    if (buffer == NULL)
    {
        return;
    }

    buffer->length = 0;
    buffer->read_index = 0;
    buffer->write_index = 0;
}

size_t GbCycleBuffer_GetSize(const GbCycleBuffer *buffer)
{
    return (buffer != NULL) ? buffer->size : 0U;
}

size_t GbCycleBuffer_GetLength(const GbCycleBuffer *buffer)
{
    return (buffer != NULL) ? buffer->length : 0U;
}

size_t GbCycleBuffer_GetFreeSize(const GbCycleBuffer *buffer)
{
    if (buffer == NULL || buffer->length > buffer->size)
    {
        return 0U;
    }

    return buffer->size - buffer->length;
}

bool GbCycleBuffer_IsEmpty(const GbCycleBuffer *buffer)
{
    return (buffer != NULL && buffer->length == 0);
}

bool GbCycleBuffer_IsFull(const GbCycleBuffer *buffer)
{
    return GbCycleBuffer_GetFreeSize(buffer) == 0U;
}

size_t GbCycleBuffer_Write(GbCycleBuffer *buffer, const void *data, size_t length)
{
    const uint8_t *source = (const uint8_t *)data;
    size_t free_size = 0;
    size_t count = 0;
    size_t first = 0;
    size_t second = 0;

    if (buffer == NULL || data == NULL || length == 0)
    {
        return 0U;
    }

    free_size = GbCycleBuffer_GetFreeSize(buffer);
    count = GB_MIN(length, free_size);

    first = GB_MIN(count, buffer->size - buffer->write_index);
    second = count - first;

    if (first > 0)
    {
        memcpy(buffer->bytes + buffer->write_index, source, first);
    }

    if (second > 0)
    {
        memcpy(buffer->bytes, source + first, second);
    }

    buffer->write_index = (buffer->write_index + count) % buffer->size;
    buffer->length += count;

    return count;
}

size_t GbCycleBuffer_Pick(const GbCycleBuffer *buffer, void *data, size_t max_length)
{
    return GbCycleBuffer_PickOffset(buffer, 0U, data, max_length);
}

size_t GbCycleBuffer_PickOffset(const GbCycleBuffer *buffer,
                              size_t offset,
                              void *data,
                              size_t max_length)
{
    uint8_t *destination = (uint8_t *)data;
    size_t readable = 0;
    size_t count = 0;
    size_t start = 0;
    size_t first = 0;
    size_t second = 0;

    if (buffer == NULL || data == NULL || max_length == 0)
    {
        return 0U;
    }

    readable = buffer->length;
    if (offset >= readable)
    {
        return 0U;
    }

    count = GB_MIN(max_length, readable - offset);
    start = (buffer->read_index + offset) % buffer->size;

    first = GB_MIN(count, buffer->size - start);
    second = count - first;

    memcpy(destination, buffer->bytes + start, first);
    if (second > 0)
    {
        memcpy(destination + first, buffer->bytes, second);
    }

    return count;
}

size_t GbCycleBuffer_Read(GbCycleBuffer *buffer, void *data, size_t max_length)
{
    size_t count = 0;

    if (buffer == NULL)
    {
        return 0U;
    }

    count = GbCycleBuffer_Pick(buffer, data, max_length);
    GbCycleBuffer_Skip(buffer, count);

    return count;
}

size_t GbCycleBuffer_Skip(GbCycleBuffer *buffer, size_t length)
{
    size_t count = 0;

    if (buffer == NULL || length == 0 || buffer->length == 0)
    {
        return 0U;
    }

    count = GB_MIN(length, buffer->length);
    buffer->read_index = (buffer->read_index + count) % buffer->size;
    buffer->length -= count;

    if (buffer->length == 0)
    {
        buffer->read_index = 0;
        buffer->write_index = 0;
    }

    return count;
}
