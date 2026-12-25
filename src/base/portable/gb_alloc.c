/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/portable/gb_alloc.h>

void *gb_malloc(size_t size)
{
    if (size == 0)
    {
        size = 1;
    }

    return malloc(size);
}

void *gb_calloc(size_t count, size_t size)
{
    if (count == 0 || size == 0)
    {
        count = 1;
        size = 1;
    }

    return calloc(count, size);
}

void *gb_realloc(void *ptr, size_t size)
{
    if (size == 0)
    {
        gb_free(ptr);
        return NULL;
    }

    return realloc(ptr, size);
}

void gb_free(void *ptr)
{
    if (ptr != NULL)
    {
        free(ptr);
    }
}
