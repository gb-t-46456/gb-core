/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_BOOLEAN_H
#define GB_BASE_JSON_BOOLEAN_H

#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

GB_BASE_API GbJsonBoolean *GbJsonBoolean_New(bool value);
GB_BASE_API void GbJsonBoolean_Delete(GbJsonBoolean *boolean);
GB_BASE_API bool GbJsonBoolean_Equals(const GbJsonBoolean *boolean, const GbJsonBoolean *other);
GB_BASE_API bool GbJsonBoolean_GetValue(const GbJsonBoolean *boolean);

GB_END_DECLS

#endif /* GB_BASE_JSON_BOOLEAN_H */
