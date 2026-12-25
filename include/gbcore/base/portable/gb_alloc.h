/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_ALLOC_H
#define GB_BASE_TINY_ALLOC_H

#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/*
 * Thin allocation wrappers.  They exist so that a host project can route
 * gb-core base allocations through a custom allocator by providing its own
 * definitions, and so that every allocation is zero checked in one place.
 *
 * gb-core base always calls gb_free() on memory it owns; never mix these with
 * the C library directly.
 */
GB_BASE_API void *gb_malloc(size_t size);
GB_BASE_API void *gb_calloc(size_t count, size_t size);
GB_BASE_API void *gb_realloc(void *ptr, size_t size);
GB_BASE_API void gb_free(void *ptr);

/* Duplicate a NUL terminated string.  Returns NULL when str is NULL or on
 * allocation failure. */
GB_BASE_API char *gb_strdup(const char *str);

/* Duplicate at most maxlen bytes of str and NUL terminate the result. */
GB_BASE_API char *gb_strndup(const char *str, size_t maxlen);

GB_END_DECLS

#endif /* GB_BASE_TINY_ALLOC_H */
