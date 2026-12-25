/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/container/gb_map.h>

static void gb_map_drop_item(GbMap *map, GbMapItem *item)
{
    if (item == NULL)
    {
        return;
    }

    if (map->delete_listener != NULL)
    {
        map->delete_listener(item->value, map->context);
    }

    GbMapItem_Delete(item);
}

static GbMapItem *gb_map_find_item(const GbMap *map, const char *key)
{
    const GbListNode *node = NULL;

    if (map == NULL || key == NULL)
    {
        return NULL;
    }

    for (node = map->items.first; node != NULL; node = node->next)
    {
        GbMapItem *item = (GbMapItem *)node->data;

        if (item != NULL && GbMapItem_KeyEquals(item, key))
        {
            return item;
        }
    }

    return NULL;
}

void GbMap_Construct(GbMap *map)
{
    if (map == NULL)
    {
        return;
    }

    GbList_Construct(&map->items);
    map->delete_listener = NULL;
    map->context = NULL;
}

void GbMap_Clear(GbMap *map)
{
    GbListNode *node = NULL;

    if (map == NULL)
    {
        return;
    }

    node = map->items.first;
    while (node != NULL)
    {
        GbListNode *next = node->next;

        gb_map_drop_item(map, (GbMapItem *)node->data);
        gb_free(node);
        node = next;
    }

    map->items.first = NULL;
    map->items.last = NULL;
    map->items.size = 0;
}

void GbMap_Dispose(GbMap *map)
{
    if (map == NULL)
    {
        return;
    }

    GbMap_Clear(map);
    map->delete_listener = NULL;
    map->context = NULL;
}

GbMap *GbMap_New(void)
{
    GbMap *map = (GbMap *)gb_malloc(sizeof(GbMap));

    if (map == NULL)
    {
        return NULL;
    }

    GbMap_Construct(map);
    return map;
}

void GbMap_Delete(GbMap *map)
{
    if (map == NULL)
    {
        return;
    }

    GbMap_Dispose(map);
    gb_free(map);
}

void GbMap_SetDeleteListener(GbMap *map, GbMapValueDeleteListener listener, void *context)
{
    if (map == NULL)
    {
        return;
    }

    map->delete_listener = listener;
    map->context = context;
}

uint32_t GbMap_GetSize(const GbMap *map)
{
    return (map != NULL) ? map->items.size : 0U;
}

bool GbMap_IsEmpty(const GbMap *map)
{
    return (map == NULL) || (map->items.size == 0);
}

bool GbMap_ContainsKey(const GbMap *map, const char *key)
{
    return gb_map_find_item(map, key) != NULL;
}

GbMapItem *GbMap_GetItem(const GbMap *map, const char *key)
{
    return gb_map_find_item(map, key);
}

void *GbMap_GetValue(const GbMap *map, const char *key)
{
    GbMapItem *item = gb_map_find_item(map, key);
    return (item != NULL) ? item->value : NULL;
}

GbRet GbMap_Put(GbMap *map, const char *key, void *value, void **old_value)
{
    GbMapItem *item = NULL;
    GbListNode *node = NULL;

    GB_RETURN_VAL_IF_FAIL(map != NULL, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(key != NULL, GB_BASE_RET_E_PARAM_INVALID);

    item = gb_map_find_item(map, key);
    if (item != NULL)
    {
        if (old_value != NULL)
        {
            *old_value = item->value;
        }

        item->value = value;
        return GB_BASE_RET_OK;
    }

    item = GbMapItem_New(key, value);
    if (item == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    node = GbList_AddTail(&map->items, item);
    if (node == NULL)
    {
        GbMapItem_Delete(item);
        return GB_BASE_RET_E_NO_MEMORY;
    }

    if (old_value != NULL)
    {
        *old_value = NULL;
    }

    return GB_BASE_RET_OK;
}

GbRet GbMap_Insert(GbMap *map, const char *key, void *value)
{
    void *old_value = NULL;
    GbRet ret = GB_BASE_RET_OK;

    if (map == NULL || key == NULL)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    if (gb_map_find_item(map, key) != NULL)
    {
        return GB_BASE_RET_E_EXIST;
    }

    ret = GbMap_Put(map, key, value, &old_value);
    return ret;
}

GbRet GbMap_Erase(GbMap *map, const char *key)
{
    GbListNode *node = NULL;

    if (map == NULL || key == NULL)
    {
        return GB_BASE_RET_E_PARAM_INVALID;
    }

    for (node = map->items.first; node != NULL; node = node->next)
    {
        GbMapItem *item = (GbMapItem *)node->data;

        if (item != NULL && GbMapItem_KeyEquals(item, key))
        {
            /* Unlink first: GbMapItem_Delete() frees the item. */
            GbList_Remove(&map->items, item);
            gb_map_drop_item(map, item);
            return GB_BASE_RET_OK;
        }
    }

    return GB_BASE_RET_E_NOT_FOUND;
}

GbMapItem *GbMap_GetItemAt(const GbMap *map, uint32_t index)
{
    if (map == NULL)
    {
        return NULL;
    }

    return (GbMapItem *)GbList_GetAt(&map->items, index);
}

void GbMap_Foreach(GbMap *map, GbMapVisitor visitor, void *context)
{
    GbListNode *node = NULL;

    if (map == NULL || visitor == NULL)
    {
        return;
    }

    for (node = map->items.first; node != NULL; )
    {
        GbListNode *next = node->next;
        GbMapItem *item = (GbMapItem *)node->data;

        if (item != NULL && !visitor(item->key, item->value, context))
        {
            break;
        }

        node = next;
    }
}
