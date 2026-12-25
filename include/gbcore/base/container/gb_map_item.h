/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_MAP_ITEM_H
#define GB_BASE_TINY_MAP_ITEM_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/*
 * One key/value pair.  The key is copied and owned by the item.  The value
 * is owned by the caller (or by the map's delete listener).
 */
typedef struct
{
    char *key;
    void *value;
} GbMapItem;

GB_BASE_API GbMapItem *GbMapItem_New(const char *key, void *value);
GB_BASE_API void GbMapItem_Delete(GbMapItem *item);

GB_BASE_API const char *GbMapItem_GetKey(const GbMapItem *item);
GB_BASE_API void *GbMapItem_GetValue(const GbMapItem *item);
GB_BASE_API void GbMapItem_SetValue(GbMapItem *item, void *value);

/* Case sensitive key comparison. */
GB_BASE_API bool GbMapItem_KeyEquals(const GbMapItem *item, const char *key);

GB_END_DECLS

#endif /* GB_BASE_TINY_MAP_ITEM_H */
