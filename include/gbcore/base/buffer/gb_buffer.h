/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_BUFFER_H
#define GB_BASE_BUFFER_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/* Growable byte buffer.  The internal storage is always followed by a NUL
 * byte, so a buffer holding text can be passed to C string functions. */
typedef struct
{
    uint8_t *bytes;
    size_t length;   /* valid bytes */
    size_t capacity; /* allocated bytes, excluding the trailing NUL */
} GbBuffer;

/* Construct an empty buffer with room for capacity bytes.  A zero capacity
 * is allowed; the buffer grows on demand. */
GB_BASE_API GbRet GbBuffer_Construct(GbBuffer *buffer, size_t capacity);
GB_BASE_API void GbBuffer_Dispose(GbBuffer *buffer);
GB_BASE_API GbBuffer *GbBuffer_New(size_t capacity);
GB_BASE_API void GbBuffer_Delete(GbBuffer *buffer);

GB_BASE_API uint8_t *GbBuffer_GetBytes(GbBuffer *buffer);
GB_BASE_API const uint8_t *GbBuffer_GetBytesConst(const GbBuffer *buffer);
GB_BASE_API size_t GbBuffer_GetLength(const GbBuffer *buffer);
GB_BASE_API size_t GbBuffer_GetCapacity(const GbBuffer *buffer);
GB_BASE_API bool GbBuffer_IsEmpty(const GbBuffer *buffer);

/* Ensure room for at least capacity bytes. */
GB_BASE_API GbRet GbBuffer_Reserve(GbBuffer *buffer, size_t capacity);

/* Set the number of valid bytes, growing the storage when needed.  Bytes
 * between the old and new length are zero filled. */
GB_BASE_API GbRet GbBuffer_SetLength(GbBuffer *buffer, size_t length);

/* Append bytes, growing the storage when needed. */
GB_BASE_API GbRet GbBuffer_Append(GbBuffer *buffer, const void *data, size_t length);
GB_BASE_API GbRet GbBuffer_AppendByte(GbBuffer *buffer, uint8_t value);

/* Append a NUL terminated string (without its NUL). */
GB_BASE_API GbRet GbBuffer_AppendString(GbBuffer *buffer, const char *string);

/* Set the valid length to zero.  The storage is kept. */
GB_BASE_API void GbBuffer_Clear(GbBuffer *buffer);

/* Release the storage; the buffer stays usable. */
GB_BASE_API void GbBuffer_Release(GbBuffer *buffer);

GB_END_DECLS

#endif /* GB_BASE_BUFFER_H */
