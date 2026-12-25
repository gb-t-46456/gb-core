/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_CHAR_UTIL_H
#define GB_BASE_TINY_CHAR_UTIL_H

#include <gbcore/base/gb_base.h>

GB_BEGIN_DECLS

/* Plain ASCII tests.  Unlike <ctype.h> they are locale independent and never
 * have undefined behaviour for negative values. */

GB_BASE_API bool gb_is_ascii(int c);
GB_BASE_API bool gb_is_control(int c);

/* RFC 3261 "tspecial" set: the separators of an HTTP/SIP header value. */
GB_BASE_API bool gb_is_tspecial(int c);

GB_BASE_API bool gb_is_digit(int c);
GB_BASE_API bool gb_is_hex(char c);

GB_END_DECLS

#endif /* GB_BASE_TINY_CHAR_UTIL_H */
