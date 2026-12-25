/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_STR_SPLIT_H
#define GB_BASE_TINY_STR_SPLIT_H

#include <gbcore/base/gb_base.h>

GB_BEGIN_DECLS

#define GB_STR_SPLIT_GROUP_SIZE 128U

/*
 * Split str on every occurrence of separator into fixed size groups.
 *
 * Empty fields are kept: "a--b" yields "a", "", "b".  Groups longer than
 * GB_STR_SPLIT_GROUP_SIZE - 1 bytes are truncated.  Returns the number
 * of groups written (at most group_count); 0 when an argument is invalid or
 * separator is empty.
 *
 * usage:
 *     char group[10][GB_STR_SPLIT_GROUP_SIZE];
 *     uint32_t count = gb_str_split("urn:a:b", ":", group, 10);
 */
GB_BASE_API uint32_t gb_str_split(const char *str,
                                     const char *separator,
                                     char group[][GB_STR_SPLIT_GROUP_SIZE],
                                     uint32_t group_count);

GB_END_DECLS

#endif /* GB_BASE_TINY_STR_SPLIT_H */
