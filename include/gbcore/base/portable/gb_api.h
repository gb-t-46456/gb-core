/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_API_H
#define GB_BASE_TINY_API_H

#include <gbcore/base/portable/gb_platform.h>

/*
 * GB_BASE_SHARED is defined by the build system for consumers of a shared
 * library.  GB_BASE_EXPORTS is defined while compiling the library itself.
 * When neither is defined (static library or source drop) the API macro is
 * empty.
 *
 * GB_BASE_STATIC may be defined by consumers that link a static library
 * explicitly.
 */
#if defined(GB_BASE_STATIC) || !defined(GB_BASE_SHARED)
#  define GB_BASE_API
#elif defined(_WIN32) || defined(__CYGWIN__)
#  if defined(GB_BASE_EXPORTS)
#    define GB_BASE_API __declspec(dllexport)
#  else
#    define GB_BASE_API __declspec(dllimport)
#  endif
#elif defined(GB_BASE_COMPILER_GCC) || defined(GB_BASE_COMPILER_CLANG)
#  define GB_BASE_API __attribute__((visibility("default")))
#else
#  define GB_BASE_API
#endif

/* Compatibility aliases used by older gb-core base releases. */
#ifndef GB_BASE_API
#  define GB_BASE_API GB_BASE_API
#endif

#ifndef GB_BASE_EXPORT
#  define GB_BASE_EXPORT GB_BASE_API
#endif

#endif /* GB_BASE_TINY_API_H */
