/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_TIME_H
#define GB_BASE_TINY_TIME_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/* Microseconds since the Unix epoch (1 Jan 1970 UTC).
 *
 * On platforms without a real-time clock (ESP-IDF, bare metal) this is the
 * platform's uptime clock instead, so only differences between two values
 * are meaningful there. */
GB_BASE_API uint64_t gb_current_microsecond(void);

/* Milliseconds since the Unix epoch (see the caveat above). */
GB_BASE_API uint64_t gb_current_millisecond(void);

/* Writes the local time as "YYYY-MM-DD HH:MM:SS" into buffer. */
GB_BASE_API GbRet gb_getstrtime(char *buffer, size_t size);

/* Writes the local time using strftime()'s format. */
GB_BASE_API GbRet gb_getstrtime_format(char *buffer, size_t size, const char *format);

/* Suspend the calling thread. */
GB_BASE_API void gb_sleep_ms(uint32_t milliseconds);
GB_BASE_API void gb_sleep_us(uint32_t microseconds);

GB_END_DECLS

#endif /* GB_BASE_TINY_TIME_H */
