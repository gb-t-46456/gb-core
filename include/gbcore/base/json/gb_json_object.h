/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_OBJECT_H
#define GB_BASE_JSON_OBJECT_H

#include <gbcore/base/buffer/gb_buffer.h>
#include <gbcore/base/json/gb_json_definitions.h>

GB_BEGIN_DECLS

GB_BASE_API GbJsonObject *GbJsonObject_New(void);
GB_BASE_API GbJsonObject *GbJsonObject_NewFrom(const GbJsonObject *other);

/* Parse a JSON document whose root is an object.  Returns NULL when the
 * document is incomplete or invalid. */
GB_BASE_API GbJsonObject *GbJsonObject_NewString(const char *string);

/* Historical alias of GbJsonObject_NewString(). */
GB_BASE_API GbJsonObject *GbJsonObject_NewStringFast(const char *string);

GB_BASE_API void GbJsonObject_Delete(GbJsonObject *object);

GB_BASE_API GbRet GbJsonObject_Construct(GbJsonObject *object);
GB_BASE_API void GbJsonObject_Dispose(GbJsonObject *object);

/* Serialize into buffer (which is cleared first). */
GB_BASE_API GbRet GbJsonObject_Encode(const GbJsonObject *object,
                                            bool pretty,
                                            GbBuffer *buffer);

/* Serialize into a newly allocated string; release it with gb_free(). */
GB_BASE_API char *GbJsonObject_ToString(const GbJsonObject *object, bool pretty);

GB_BASE_API uint32_t GbJsonObject_GetSize(const GbJsonObject *object);
GB_BASE_API bool GbJsonObject_IsEmpty(const GbJsonObject *object);
GB_BASE_API bool GbJsonObject_ContainsKey(const GbJsonObject *object, const char *key);

GB_BASE_API GbJsonValue *GbJsonObject_GetValue(const GbJsonObject *object, const char *key);
GB_BASE_API GbJsonObject *GbJsonObject_GetObject(const GbJsonObject *object, const char *key);
GB_BASE_API GbJsonNumber *GbJsonObject_GetNumber(const GbJsonObject *object, const char *key);
GB_BASE_API GbJsonArray *GbJsonObject_GetArray(const GbJsonObject *object, const char *key);
GB_BASE_API GbJsonString *GbJsonObject_GetString(const GbJsonObject *object, const char *key);
GB_BASE_API GbJsonBoolean *GbJsonObject_GetBoolean(const GbJsonObject *object, const char *key);

/* Convenience accessor returning the C string of a string member, or NULL. */
GB_BASE_API const char *GbJsonObject_GetStringValue(const GbJsonObject *object, const char *key);

/* Put* functions insert or replace and take ownership of their payload.
 * When a value is replaced, the old value is released. */
GB_BASE_API GbRet GbJsonObject_PutValue(GbJsonObject *object, const char *key, GbJsonValue *value);
GB_BASE_API GbRet GbJsonObject_PutString(GbJsonObject *object, const char *key, const char *value);
GB_BASE_API GbRet GbJsonObject_PutInteger(GbJsonObject *object, const char *key, int32_t value);
GB_BASE_API GbRet GbJsonObject_PutFloat(GbJsonObject *object, const char *key, double value);
GB_BASE_API GbRet GbJsonObject_PutBoolean(GbJsonObject *object, const char *key, bool value);
GB_BASE_API GbRet GbJsonObject_PutNull(GbJsonObject *object, const char *key);
GB_BASE_API GbRet GbJsonObject_PutNumber(GbJsonObject *object, const char *key, GbJsonNumber *value);
GB_BASE_API GbRet GbJsonObject_PutObject(GbJsonObject *object, const char *key, GbJsonObject *value);
GB_BASE_API GbRet GbJsonObject_PutArray(GbJsonObject *object, const char *key, GbJsonArray *value);

/* Insert a deep copy; the caller keeps ownership of value. */
GB_BASE_API GbRet GbJsonObject_AddValue(GbJsonObject *object, const char *key, const GbJsonValue *value);

GB_BASE_API GbRet GbJsonObject_Remove(GbJsonObject *object, const char *key);

GB_BASE_API bool GbJsonObject_Equals(const GbJsonObject *object, const GbJsonObject *other);

GB_END_DECLS

#endif /* GB_BASE_JSON_OBJECT_H */
