/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_URL_SPLIT_H
#define GB_BASE_TINY_URL_SPLIT_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/*
 * Split an "http://host[:port][/uri]" URL.
 *
 *   host  receives a NUL terminated host name or IPv4 address
 *   port  receives the port number, or 80 when the URL omits it
 *   uri   receives the path and query, including the leading '/', or an
 *         empty string when the URL has no path
 *
 * Returns GB_BASE_RET_E_URL_INVALID for malformed URLs and
 * GB_BASE_RET_E_BUFFER_TRUNCATED when host or uri does not fit.
 * IPv6 literals are not supported.
 */
GB_BASE_API GbRet gb_url_split(const char *url,
                                         char host[],
                                         size_t host_size,
                                         uint16_t *port,
                                         char uri[],
                                         size_t uri_size);

GB_END_DECLS

#endif /* GB_BASE_TINY_URL_SPLIT_H */
