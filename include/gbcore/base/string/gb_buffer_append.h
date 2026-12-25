/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_BUFFER_APPEND_H
#define GB_BASE_TINY_BUFFER_APPEND_H

#include <gbcore/base/gb_base.h>

GB_BEGIN_DECLS

/*
 * Bounded append into a caller owned fixed buffer.
 *
 * buffer   storage to write into (may be NULL)
 * capacity total bytes available in buffer
 * offset   write position; must be <= capacity
 *
 * Each function returns the number of bytes written (0 on failure, when the
 * inputs are invalid or the value does not fit).  The functions only return
 * the number written, it is the caller's job to advance its own offset.
 */
GB_BASE_API size_t gb_buffer_append_byte(uint8_t *buffer,
                                            size_t capacity,
                                            size_t offset,
                                            uint8_t value);

GB_BASE_API size_t gb_buffer_append_bytes(uint8_t *buffer,
                                             size_t capacity,
                                             size_t offset,
                                             const void *data,
                                             size_t length);

/* Appends the string without its NUL terminator. */
GB_BASE_API size_t gb_buffer_append_string(char *buffer,
                                              size_t capacity,
                                              size_t offset,
                                              const char *string);

GB_END_DECLS

#endif /* GB_BASE_TINY_BUFFER_APPEND_H */
