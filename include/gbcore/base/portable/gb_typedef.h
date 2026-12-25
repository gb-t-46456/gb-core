/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_TYPEDEF_H
#define GB_BASE_TINY_TYPEDEF_H

#include <gbcore/base/portable/gb_platform.h>
#include <gbcore/base/portable/gb_api.h>

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
#  define GB_BEGIN_DECLS extern "C" {
#  define GB_END_DECLS }
#else
#  define GB_BEGIN_DECLS
#  define GB_END_DECLS
#endif

/* Compatibility aliases. */
#ifndef GB_BEGIN_DECLS
#  define GB_BEGIN_DECLS GB_BEGIN_DECLS
#  define GB_END_DECLS GB_END_DECLS
#endif

#ifndef GB_STR_EQUAL
#  define GB_STR_EQUAL(a, b) (strcmp((a), (b)) == 0)
#endif

#ifndef GB_DIM
#  define GB_DIM(a) (sizeof(a) / sizeof((a)[0]))
#endif

#ifndef GB_MIN
#  define GB_MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif

#ifndef GB_MAX
#  define GB_MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif

/* Public API annotations. */
#ifndef GB_IN
#  define GB_IN
#endif
#ifndef GB_OUT
#  define GB_OUT
#endif
#ifndef GB_NULLABLE
#  define GB_NULLABLE
#endif

#define GB_UNUSED(x) ((void)(x))

/* Argument checking macros are part of the everyday vocabulary of the
 * library, so make them available together with the basic types. */
#include <gbcore/base/log/gb_debug.h>

#endif /* GB_BASE_TINY_TYPEDEF_H */
