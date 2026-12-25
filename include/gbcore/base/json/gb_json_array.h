/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_ARRAY_H
#define GB_BASE_JSON_ARRAY_H

#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

GB_BASE_API GbJsonArray *GbJsonArray_New(void);
GB_BASE_API GbJsonArray *GbJsonArray_NewFrom(const GbJsonArray *array);
GB_BASE_API void GbJsonArray_Delete(GbJsonArray *array);

/*
 * Deep copy src into an already constructed dst.  Any previous content of
 * dst is released.  GbJsonArray_NewFrom() returns a new array rather than
 * an in-place copy, so this helper bridges the two styles.
 */
GB_BASE_API GbRet GbJsonArray_CopyInto(GbJsonArray *dst, const GbJsonArray *src);

GB_BASE_API GbRet GbJsonArray_Construct(GbJsonArray *array);
GB_BASE_API void GbJsonArray_Dispose(GbJsonArray *array);

/* Add* functions take ownership of their payload. */
GB_BASE_API GbRet GbJsonArray_AddValue(GbJsonArray *array, GbJsonValue *value);
GB_BASE_API GbRet GbJsonArray_AddString(GbJsonArray *array, const char *value);
GB_BASE_API GbRet GbJsonArray_AddInteger(GbJsonArray *array, int32_t value);
GB_BASE_API GbRet GbJsonArray_AddFloat(GbJsonArray *array, double value);
GB_BASE_API GbRet GbJsonArray_AddBoolean(GbJsonArray *array, bool value);
GB_BASE_API GbRet GbJsonArray_AddNull(GbJsonArray *array);
GB_BASE_API GbRet GbJsonArray_AddNumber(GbJsonArray *array, GbJsonNumber *value);
GB_BASE_API GbRet GbJsonArray_AddObject(GbJsonArray *array, GbJsonObject *value);
GB_BASE_API GbRet GbJsonArray_AddArray(GbJsonArray *array, GbJsonArray *value);

GB_BASE_API uint32_t GbJsonArray_GetSize(const GbJsonArray *array);
GB_BASE_API bool GbJsonArray_IsEmpty(const GbJsonArray *array);

GB_BASE_API GbJsonValue *GbJsonArray_GetValue(const GbJsonArray *array, uint32_t index);
GB_BASE_API GbJsonString *GbJsonArray_GetString(const GbJsonArray *array, uint32_t index);
GB_BASE_API GbJsonNumber *GbJsonArray_GetNumber(const GbJsonArray *array, uint32_t index);
GB_BASE_API GbJsonObject *GbJsonArray_GetObject(const GbJsonArray *array, uint32_t index);
GB_BASE_API GbJsonArray *GbJsonArray_GetArray(const GbJsonArray *array, uint32_t index);
GB_BASE_API GbJsonBoolean *GbJsonArray_GetBoolean(const GbJsonArray *array, uint32_t index);

/* Remove every element. */
GB_BASE_API void GbJsonArray_Clean(GbJsonArray *array);

GB_BASE_API bool GbJsonArray_CheckValuesType(const GbJsonArray *array, GbJsonValueType type);
GB_BASE_API bool GbJsonArray_Equals(const GbJsonArray *array, const GbJsonArray *other);

GB_END_DECLS

#endif /* GB_BASE_JSON_ARRAY_H */
