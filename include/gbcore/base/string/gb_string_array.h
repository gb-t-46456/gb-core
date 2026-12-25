/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_STRING_ARRAY_H
#define GB_BASE_STRING_ARRAY_H

#include <gbcore/base/container/gb_list.h>

GB_BEGIN_DECLS

/* Owned array of C strings backed by GbList.  The array owns its strings;
 * they are released when the array is disposed. */
typedef struct
{
    GbList values; /* char* */
} GbStringArray;

GB_BASE_API GbRet GbStringArray_Construct(GbStringArray *array);
GB_BASE_API void GbStringArray_Dispose(GbStringArray *array);
GB_BASE_API GbStringArray *GbStringArray_New(void);
GB_BASE_API void GbStringArray_Delete(GbStringArray *array);

/* Split string on separator into an owned array.  Empty fields are kept.
 * Returns NULL when string or separator is NULL or empty, or on allocation
 * failure. */
GB_BASE_API GbStringArray *GbStringArray_NewString(const char *string, const char *separator);

/* Append a copy of value; returns the list node on success. */
GB_BASE_API GbListNode *GbStringArray_Add(GbStringArray *array, const char *value);

GB_BASE_API uint32_t GbStringArray_GetSize(const GbStringArray *array);
GB_BASE_API const char *GbStringArray_GetAt(const GbStringArray *array, uint32_t index);

GB_END_DECLS

#endif /* GB_BASE_STRING_ARRAY_H */
