/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_PLATFORM_H
#define GB_BASE_TINY_PLATFORM_H

/*
 * Platform detection.
 *
 * Every other gb-core base header includes this file first.  The canonical
 * macros below may also be defined by the build system, which is the
 * recommended way to select a platform when cross compiling.
 */

#if defined(_WIN32) || defined(__WIN32__)
#  if !defined(GB_BASE_PLATFORM_WINDOWS)
#    define GB_BASE_PLATFORM_WINDOWS 1
#  endif
#elif defined(__APPLE__)
#  if !defined(GB_BASE_PLATFORM_APPLE)
#    define GB_BASE_PLATFORM_APPLE 1
#  endif
#elif defined(__ANDROID__)
#  if !defined(GB_BASE_PLATFORM_ANDROID)
#    define GB_BASE_PLATFORM_ANDROID 1
#  endif
#elif defined(__linux__)
#  if !defined(GB_BASE_PLATFORM_LINUX)
#    define GB_BASE_PLATFORM_LINUX 1
#  endif
#endif

/* Legacy platform selects, kept so existing toolchains keep working. */
#if defined(ESP32) && !defined(GB_BASE_PLATFORM_ESP32)
#  define GB_BASE_PLATFORM_ESP32 1
#endif
#if defined(ESP8266) && !defined(GB_BASE_PLATFORM_ESP8266)
#  define GB_BASE_PLATFORM_ESP8266 1
#endif
#if defined(MT7697) && !defined(GB_BASE_PLATFORM_MT7697)
#  define GB_BASE_PLATFORM_MT7697 1
#endif
#if defined(N32G45X) && !defined(GB_BASE_PLATFORM_N32G45X)
#  define GB_BASE_PLATFORM_N32G45X 1
#endif
#if defined(__OPENWRT_MT7688__) && !defined(GB_BASE_PLATFORM_OPENWRT_MT7688)
#  define GB_BASE_PLATFORM_OPENWRT_MT7688 1
#endif

#if defined(GB_BASE_PLATFORM_LINUX) || defined(GB_BASE_PLATFORM_ANDROID) || \
    defined(GB_BASE_PLATFORM_APPLE) || defined(GB_BASE_PLATFORM_OPENWRT_MT7688)
#  define GB_BASE_PLATFORM_POSIX 1
#endif

#if defined(GB_BASE_PLATFORM_POSIX) && !defined(GB_BASE_NO_PTHREAD)
#  define GB_HAS_PTHREAD 1
#else
#  define GB_HAS_PTHREAD 0
#endif

/* Compiler detection. */
#if defined(_MSC_VER)
#  define GB_BASE_COMPILER_MSVC 1
#elif defined(__clang__)
#  define GB_BASE_COMPILER_CLANG 1
#elif defined(__GNUC__)
#  define GB_BASE_COMPILER_GCC 1
#endif

/* Inline helper used by headers. */
#if defined(_MSC_VER)
#  define GB_INLINE static __inline
#elif defined(__GNUC__) || defined(__clang__)
#  define GB_INLINE static inline __attribute__((unused))
#else
#  define GB_INLINE static inline
#endif

/* Backwards-compatible spelling. */

#if defined(GB_BASE_COMPILER_GCC) || defined(GB_BASE_COMPILER_CLANG)
#  define GB_FORMAT_PRINTF(fmt_index, args_index) \
    __attribute__((format(printf, fmt_index, args_index)))
#  define GB_DEPRECATED __attribute__((deprecated))
#else
#  define GB_FORMAT_PRINTF(fmt_index, args_index)
#  define GB_DEPRECATED
#endif

#endif /* GB_BASE_TINY_PLATFORM_H */
