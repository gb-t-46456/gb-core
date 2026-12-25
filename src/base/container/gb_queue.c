/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/container/gb_queue.h>

void GbQueue_Construct(GbQueue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    GbList_Construct(&queue->list);
}

void GbQueue_Dispose(GbQueue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    GbList_Dispose(&queue->list);
}

GbQueue *GbQueue_New(void)
{
    GbQueue *queue = (GbQueue *)gb_malloc(sizeof(GbQueue));

    if (queue == NULL)
    {
        return NULL;
    }

    GbQueue_Construct(queue);
    return queue;
}

void GbQueue_Delete(GbQueue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    GbQueue_Dispose(queue);
    gb_free(queue);
}

uint32_t GbQueue_GetSize(const GbQueue *queue)
{
    return (queue != NULL) ? GbList_GetSize(&queue->list) : 0U;
}

bool GbQueue_IsEmpty(const GbQueue *queue)
{
    return (queue == NULL) || GbList_IsEmpty(&queue->list);
}

void *GbQueue_Head(const GbQueue *queue)
{
    return (queue != NULL) ? GbList_GetHead(&queue->list) : NULL;
}

bool GbQueue_Push(GbQueue *queue, void *data)
{
    if (queue == NULL)
    {
        return false;
    }

    return GbList_AddTail(&queue->list, data) != NULL;
}

void *GbQueue_Pop(GbQueue *queue)
{
    if (queue == NULL)
    {
        return NULL;
    }

    return GbList_RemoveHead(&queue->list);
}

void GbQueue_Clear(GbQueue *queue)
{
    if (queue == NULL)
    {
        return;
    }

    GbList_RemoveAll(&queue->list);
}
