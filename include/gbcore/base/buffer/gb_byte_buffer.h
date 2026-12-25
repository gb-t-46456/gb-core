/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_BYTE_BUFFER_H
#define GB_BASE_BYTE_BUFFER_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/* Fixed capacity linear byte buffer.
 *
 *   [ consumed | unread | free ]
 *      offset    length   size
 *
 * Bytes are appended at length and consumed at offset.  Compact() moves the
 * unread region back to the start so the free region becomes contiguous. */
typedef struct
{
    uint8_t *bytes;
    size_t size;   /* capacity */
    size_t offset; /* read position */
    size_t length; /* write position */
} GbByteBuffer;

GB_BASE_API GbRet GbByteBuffer_Construct(GbByteBuffer *buffer, size_t size);
GB_BASE_API void GbByteBuffer_Dispose(GbByteBuffer *buffer);
GB_BASE_API GbByteBuffer *GbByteBuffer_New(size_t size);
GB_BASE_API void GbByteBuffer_Delete(GbByteBuffer *buffer);

/* Reset the read and write positions. */
GB_BASE_API void GbByteBuffer_Clear(GbByteBuffer *buffer);

/* Move the unread bytes back to the start of the storage. */
GB_BASE_API void GbByteBuffer_Compact(GbByteBuffer *buffer);

GB_BASE_API uint8_t *GbByteBuffer_GetBytes(GbByteBuffer *buffer);
GB_BASE_API const uint8_t *GbByteBuffer_GetBytesConst(const GbByteBuffer *buffer);
GB_BASE_API size_t GbByteBuffer_GetSize(const GbByteBuffer *buffer);
GB_BASE_API size_t GbByteBuffer_GetLength(const GbByteBuffer *buffer);
GB_BASE_API size_t GbByteBuffer_GetOffset(const GbByteBuffer *buffer);

/* Bytes available for reading. */
GB_BASE_API size_t GbByteBuffer_GetReadableSize(const GbByteBuffer *buffer);

/* Bytes available for writing before Compact() is needed. */
GB_BASE_API size_t GbByteBuffer_GetWritableSize(const GbByteBuffer *buffer);

GB_BASE_API bool GbByteBuffer_IsEmpty(const GbByteBuffer *buffer);
GB_BASE_API bool GbByteBuffer_IsFull(const GbByteBuffer *buffer);

/* Append one byte / a run of bytes.  Returns false when the buffer is full. */
GB_BASE_API bool GbByteBuffer_Put(GbByteBuffer *buffer, uint8_t value);
GB_BASE_API size_t GbByteBuffer_Add(GbByteBuffer *buffer, const void *data, size_t length);

/* Consume one byte / up to max_length bytes.  Returns the consumed count. */
GB_BASE_API bool GbByteBuffer_Get(GbByteBuffer *buffer, uint8_t *value);
GB_BASE_API size_t GbByteBuffer_Read(GbByteBuffer *buffer, void *data, size_t max_length);

/* Copy without consuming. */
GB_BASE_API size_t GbByteBuffer_Pick(const GbByteBuffer *buffer, void *data, size_t max_length);

/* Copy without consuming, starting offset bytes after the read position. */
GB_BASE_API size_t GbByteBuffer_PickOffset(const GbByteBuffer *buffer,
                                          size_t offset,
                                          void *data,
                                          size_t max_length);

GB_END_DECLS

#endif /* GB_BASE_BYTE_BUFFER_H */
