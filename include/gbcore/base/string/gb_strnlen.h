/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_STRNLEN_H
#define GB_BASE_TINY_STRNLEN_H

#include <gbcore/base/gb_base.h>

GB_BEGIN_DECLS

/* Portable strlen() bounded by maxlen: never reads more than maxlen bytes.
 * Returns 0 for NULL. */
GB_BASE_API size_t gb_strnlen(const char *s, size_t maxlen);

GB_END_DECLS

#endif /* GB_BASE_TINY_STRNLEN_H */
