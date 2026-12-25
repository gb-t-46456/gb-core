/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/container/gb_map_item.h>
#include <gbcore/base/portable/gb_strdup.h>

GbMapItem *GbMapItem_New(const char *key, void *value)
{
    GbMapItem *item = NULL;

    if (key == NULL)
    {
        return NULL;
    }

    item = (GbMapItem *)gb_malloc(sizeof(GbMapItem));
    if (item == NULL)
    {
        return NULL;
    }

    item->key = gb_strdup(key);
    if (item->key == NULL)
    {
        gb_free(item);
        return NULL;
    }

    item->value = value;
    return item;
}

void GbMapItem_Delete(GbMapItem *item)
{
    if (item == NULL)
    {
        return;
    }

    gb_free(item->key);
    item->key = NULL;
    item->value = NULL;
    gb_free(item);
}

const char *GbMapItem_GetKey(const GbMapItem *item)
{
    return (item != NULL) ? item->key : NULL;
}

void *GbMapItem_GetValue(const GbMapItem *item)
{
    return (item != NULL) ? item->value : NULL;
}

void GbMapItem_SetValue(GbMapItem *item, void *value)
{
    if (item != NULL)
    {
        item->value = value;
    }
}

bool GbMapItem_KeyEquals(const GbMapItem *item, const char *key)
{
    if (item == NULL || item->key == NULL || key == NULL)
    {
        return false;
    }

    return GB_STR_EQUAL(item->key, key);
}
