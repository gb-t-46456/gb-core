/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_MAP_H
#define GB_BASE_TINY_MAP_H

#include <gbcore/base/container/gb_list.h>
#include <gbcore/base/container/gb_map_item.h>

GB_BEGIN_DECLS

/* Called for every value the map drops.  The listener is responsible for
 * freeing the value itself; the map frees the key. */
typedef void (*GbMapValueDeleteListener)(void *value, void *context);

/* Visit one item; return false to stop. */
typedef bool (*GbMapVisitor)(const char *key, void *value, void *context);

/*
 * Insertion ordered string-keyed map.  Keys are copied.  Lookup is a linear
 * scan, which is the right trade-off for the small collections the embedded
 * target deals with.
 */
typedef struct
{
    GbList items; /* GbMapItem* */
    GbMapValueDeleteListener delete_listener;
    void *context;
} GbMap;

GB_BASE_API void GbMap_Construct(GbMap *map);
GB_BASE_API void GbMap_Dispose(GbMap *map);
GB_BASE_API GbMap *GbMap_New(void);
GB_BASE_API void GbMap_Delete(GbMap *map);

GB_BASE_API void GbMap_SetDeleteListener(GbMap *map,
                                            GbMapValueDeleteListener listener,
                                            void *context);

GB_BASE_API uint32_t GbMap_GetSize(const GbMap *map);
GB_BASE_API bool GbMap_IsEmpty(const GbMap *map);

GB_BASE_API bool GbMap_ContainsKey(const GbMap *map, const char *key);
GB_BASE_API GbMapItem *GbMap_GetItem(const GbMap *map, const char *key);
GB_BASE_API void *GbMap_GetValue(const GbMap *map, const char *key);

/* Insert or replace.  When the key already exists the previous value is
 * returned through old_value (if old_value is not NULL) and the caller owns
 * it; the delete listener is not invoked for replaced values. */
GB_BASE_API GbRet GbMap_Put(GbMap *map, const char *key, void *value, void **old_value);

/* Insert only when the key is absent; returns GB_BASE_RET_E_EXIST otherwise. */
GB_BASE_API GbRet GbMap_Insert(GbMap *map, const char *key, void *value);

/* Remove one key.  The value is passed to the delete listener when one is
 * installed. */
GB_BASE_API GbRet GbMap_Erase(GbMap *map, const char *key);

/* Remove everything, invoking the delete listener for each value. */
GB_BASE_API void GbMap_Clear(GbMap *map);

GB_BASE_API GbMapItem *GbMap_GetItemAt(const GbMap *map, uint32_t index);

GB_BASE_API void GbMap_Foreach(GbMap *map, GbMapVisitor visitor, void *context);

GB_END_DECLS

#endif /* GB_BASE_TINY_MAP_H */
