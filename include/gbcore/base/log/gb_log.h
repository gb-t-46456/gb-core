/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_GB_BASE_LOG_H
#define GB_BASE_GB_BASE_LOG_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

#include <stdarg.h>

GB_BEGIN_DECLS

typedef enum
{
    GB_BASE_LOG_LEVEL_UNKNOWN = 0,
    GB_BASE_LOG_LEVEL_VERBOSE = 1,
    GB_BASE_LOG_LEVEL_DEBUG   = 2,
    GB_BASE_LOG_LEVEL_INFO    = 3,
    GB_BASE_LOG_LEVEL_WARN    = 4,
    GB_BASE_LOG_LEVEL_ERROR   = 5
} GbBaseLogLevel;

/* Log to the console.  tag may be NULL. */
GB_BASE_API GbRet gb_base_log_init(const char *tag, GbBaseLogLevel level);

/* Append to a file.  The file is created when missing. */
GB_BASE_API GbRet gb_base_log_init_file(const char *tag, GbBaseLogLevel level, const char *path);

GB_BASE_API void gb_base_log_close(void);
GB_BASE_API void gb_base_log_set_level(GbBaseLogLevel level);
GB_BASE_API GbBaseLogLevel gb_base_log_get_level(void);

/* Write one formatted record.  Prefer the GB_BASE_LOG_* macros below. */
GB_BASE_API void gb_base_log_write(GbBaseLogLevel level,
                                 const char *file,
                                 int line,
                                 const char *format,
                                 ...) GB_FORMAT_PRINTF(4, 5);

GB_BASE_API void gb_base_log_vwrite(GbBaseLogLevel level,
                                  const char *file,
                                  int line,
                                  const char *format,
                                  va_list args);

/* Dump data as a hex + ASCII table through the log. */
GB_BASE_API void gb_base_print_binary(const void *data, size_t size);

#define GB_BASE_LOG_VERBOSE(...) gb_base_log_write(GB_BASE_LOG_LEVEL_VERBOSE, __FILE__, __LINE__, __VA_ARGS__)
#define GB_BASE_LOG_DEBUG(...)   gb_base_log_write(GB_BASE_LOG_LEVEL_DEBUG,   __FILE__, __LINE__, __VA_ARGS__)
#define GB_BASE_LOG_INFO(...)    gb_base_log_write(GB_BASE_LOG_LEVEL_INFO,    __FILE__, __LINE__, __VA_ARGS__)
#define GB_BASE_LOG_WARN(...)    gb_base_log_write(GB_BASE_LOG_LEVEL_WARN,    __FILE__, __LINE__, __VA_ARGS__)
#define GB_BASE_LOG_ERROR(...)   gb_base_log_write(GB_BASE_LOG_LEVEL_ERROR,   __FILE__, __LINE__, __VA_ARGS__)


GB_END_DECLS

#endif /* GB_BASE_GB_BASE_LOG_H */
