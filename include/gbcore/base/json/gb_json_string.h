/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_STRING_H
#define GB_BASE_JSON_STRING_H

#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

GB_BASE_API GbJsonString *GbJsonString_New(const char *value);

/* Copy exactly length bytes; the result is NUL terminated.  length may
 * cover embedded NUL bytes. */
GB_BASE_API GbJsonString *GbJsonString_NewLength(const char *value, size_t length);

GB_BASE_API void GbJsonString_Delete(GbJsonString *string);

GB_BASE_API bool GbJsonString_Equals(const GbJsonString *string, const GbJsonString *other);

GB_BASE_API const char *GbJsonString_GetValue(const GbJsonString *string);
GB_BASE_API size_t GbJsonString_GetLength(const GbJsonString *string);

GB_END_DECLS

#endif /* GB_BASE_JSON_STRING_H */
