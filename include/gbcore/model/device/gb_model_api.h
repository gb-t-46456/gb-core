/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_TINYSPEC_API_H
#define GB_MODEL_TINYSPEC_API_H

#include <gbcore/base/portable/gb_platform.h>

/*
 * GB_MODEL_SHARED is defined by the build system for consumers of a shared
 * library.  GB_MODEL_EXPORTS is defined while compiling the library itself.
 * When neither is defined (static library or source drop) the API macro is
 * empty.
 *
 * GB_MODEL_STATIC may be defined by consumers that link a static library
 * explicitly.
 */
#if defined(GB_MODEL_STATIC) || !defined(GB_MODEL_SHARED)
#  define GB_MODEL_API
#elif defined(_WIN32) || defined(__CYGWIN__)
#  if defined(GB_MODEL_EXPORTS)
#    define GB_MODEL_API __declspec(dllexport)
#  else
#    define GB_MODEL_API __declspec(dllimport)
#  endif
#elif defined(GB_BASE_COMPILER_GCC) || defined(GB_BASE_COMPILER_CLANG)
#  define GB_MODEL_API __attribute__((visibility("default")))
#else
#  define GB_MODEL_API
#endif

#endif /* GB_MODEL_TINYSPEC_API_H */
