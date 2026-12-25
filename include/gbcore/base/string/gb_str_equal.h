/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_STR_EQUAL_H
#define GB_BASE_TINY_STR_EQUAL_H

#include <gbcore/base/gb_base.h>

GB_BEGIN_DECLS

/* Compare two NUL terminated strings.  NULL equals NULL; NULL never equals a
 * non-NULL string.  Case folding is ASCII only. */
GB_BASE_API bool gb_str_equal(const char *a, const char *b, bool ignore_case);

GB_END_DECLS

#endif /* GB_BASE_TINY_STR_EQUAL_H */
