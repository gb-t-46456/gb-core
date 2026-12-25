/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_CYCLE_BUFFER_H
#define GB_BASE_CYCLE_BUFFER_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/* Ring buffer.  New bytes are written at write_index and consumed from
 * read_index; length counts the unread bytes.  Writes never overwrite unread
 * data: when the buffer is full the extra bytes are dropped and the caller
 * is told how many were accepted. */
typedef struct
{
    uint8_t *bytes;
    size_t size;
    size_t length;
    size_t read_index;
    size_t write_index;
} GbCycleBuffer;

GB_BASE_API GbRet GbCycleBuffer_Construct(GbCycleBuffer *buffer, size_t size);
GB_BASE_API void GbCycleBuffer_Dispose(GbCycleBuffer *buffer);
GB_BASE_API GbCycleBuffer *GbCycleBuffer_New(size_t size);
GB_BASE_API void GbCycleBuffer_Delete(GbCycleBuffer *buffer);

/* Drop every unread byte. */
GB_BASE_API void GbCycleBuffer_Reset(GbCycleBuffer *buffer);

GB_BASE_API size_t GbCycleBuffer_GetSize(const GbCycleBuffer *buffer);
GB_BASE_API size_t GbCycleBuffer_GetLength(const GbCycleBuffer *buffer);
GB_BASE_API size_t GbCycleBuffer_GetFreeSize(const GbCycleBuffer *buffer);
GB_BASE_API bool GbCycleBuffer_IsEmpty(const GbCycleBuffer *buffer);
GB_BASE_API bool GbCycleBuffer_IsFull(const GbCycleBuffer *buffer);

/* Append up to length bytes; returns the number accepted. */
GB_BASE_API size_t GbCycleBuffer_Write(GbCycleBuffer *buffer, const void *data, size_t length);

/* Copy up to max_length unread bytes without consuming them. */
GB_BASE_API size_t GbCycleBuffer_Pick(const GbCycleBuffer *buffer, void *data, size_t max_length);

/* Copy up to max_length bytes starting offset bytes after the read
 * position, without consuming them. */
GB_BASE_API size_t GbCycleBuffer_PickOffset(const GbCycleBuffer *buffer,
                                           size_t offset,
                                           void *data,
                                           size_t max_length);

/* Copy and consume up to max_length bytes; returns the number consumed. */
GB_BASE_API size_t GbCycleBuffer_Read(GbCycleBuffer *buffer, void *data, size_t max_length);

/* Consume up to length bytes without copying; returns the number consumed. */
GB_BASE_API size_t GbCycleBuffer_Skip(GbCycleBuffer *buffer, size_t length);

GB_END_DECLS

#endif /* GB_BASE_CYCLE_BUFFER_H */
