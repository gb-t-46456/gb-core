/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_VALUE_H
#define GB_BASE_JSON_VALUE_H

#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

/* All constructors below take ownership of the payload they are given. */

GB_BASE_API GbJsonValue *GbJsonValue_New(void); /* GB_JSON_UNDEFINED */
GB_BASE_API GbJsonValue *GbJsonValue_NewString(const char *value);
GB_BASE_API GbJsonValue *GbJsonValue_NewStringLength(const char *value, size_t length);
GB_BASE_API GbJsonValue *GbJsonValue_NewInteger(int32_t value);
GB_BASE_API GbJsonValue *GbJsonValue_NewFloat(double value);
GB_BASE_API GbJsonValue *GbJsonValue_NewBoolean(bool value);
GB_BASE_API GbJsonValue *GbJsonValue_NewNull(void);
GB_BASE_API GbJsonValue *GbJsonValue_NewNumber(GbJsonNumber *number);
GB_BASE_API GbJsonValue *GbJsonValue_NewObject(GbJsonObject *object);
GB_BASE_API GbJsonValue *GbJsonValue_NewArray(GbJsonArray *array);

/* Generic constructor.  For GB_JSON_NULL, value is ignored.  Returns NULL when
 * value is required but NULL. */
GB_BASE_API GbJsonValue *GbJsonValue_NewValue(GbJsonValueType type, void *value);

/* Deep copy. */
GB_BASE_API GbJsonValue *GbJsonValue_NewFrom(const GbJsonValue *other);

GB_BASE_API void GbJsonValue_Delete(GbJsonValue *value);

GB_BASE_API bool GbJsonValue_Equals(const GbJsonValue *value, const GbJsonValue *other);

GB_END_DECLS

#endif /* GB_BASE_JSON_VALUE_H */
