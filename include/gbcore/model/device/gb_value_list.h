/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_CONSTRAINT_VALUE_LIST_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_CONSTRAINT_VALUE_LIST_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_model_base.h>

GB_BEGIN_DECLS

/* One value-list entry.  The value is the enumerated/bitmap value; bit is set
 * for bitmap entries (isBit == true) and carries the same value as bit index. */
typedef struct
{
    GbJsonValue *value;
    char        *description;
    bool         isBit;
    uint32_t     bit;
} GbValueListEntry;

typedef struct
{
    GbList        list; /* GbValueListEntry* */
} GbValueList;

GB_MODEL_API
GbValueList* GbValueList_New(void);

GB_MODEL_API
GbValueList* GbValueList_NewFrom(GbJsonArray *array);

GB_MODEL_API
void GbValueList_Delete(GbValueList *thiz);

GB_MODEL_API
GbRet GbValueList_Put(GbValueList *thiz, GbJsonValue *value);

/** Append an entry with display metadata (description/bitmap index). */
GB_MODEL_API
GbRet GbValueList_PutEx(GbValueList *thiz, GbJsonValue *value,
                        const char *description, bool isBit, uint32_t bit);

GB_MODEL_API
uint32_t GbValueList_GetSize(const GbValueList *thiz);

GB_MODEL_API
const GbValueListEntry *GbValueList_GetAt(const GbValueList *thiz, uint32_t index);

GB_MODEL_API
bool GbValueList_CheckValue(GbValueList *thiz, GbJsonValue *value);

GB_MODEL_API
bool GbValueList_CheckBitmapValue(GbValueList *thiz, GbJsonValue *value);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_PROPERTY_CONSTRAINT_VALUE_LIST_H */
