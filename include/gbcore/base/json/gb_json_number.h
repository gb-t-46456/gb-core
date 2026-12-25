/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_NUMBER_H
#define GB_BASE_JSON_NUMBER_H

#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

GB_BASE_API GbJsonNumber *GbJsonNumber_NewInteger(int32_t value);
GB_BASE_API GbJsonNumber *GbJsonNumber_NewFloat(double value);
GB_BASE_API void GbJsonNumber_Delete(GbJsonNumber *number);

GB_BASE_API bool GbJsonNumber_Equals(const GbJsonNumber *number, const GbJsonNumber *other);

GB_BASE_API bool GbJsonNumber_IsInteger(const GbJsonNumber *number);
GB_BASE_API int32_t GbJsonNumber_GetInteger(const GbJsonNumber *number);
GB_BASE_API double GbJsonNumber_GetFloat(const GbJsonNumber *number);

GB_END_DECLS

#endif /* GB_BASE_JSON_NUMBER_H */
