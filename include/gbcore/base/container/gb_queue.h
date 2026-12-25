/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_QUEUE_H
#define GB_BASE_TINY_QUEUE_H

#include <gbcore/base/container/gb_list.h>

GB_BEGIN_DECLS

/* FIFO queue built on GbList.  Head is the oldest element. */
typedef struct
{
    GbList list;
} GbQueue;

GB_BASE_API void GbQueue_Construct(GbQueue *queue);
GB_BASE_API void GbQueue_Dispose(GbQueue *queue);
GB_BASE_API GbQueue *GbQueue_New(void);
GB_BASE_API void GbQueue_Delete(GbQueue *queue);

GB_BASE_API uint32_t GbQueue_GetSize(const GbQueue *queue);
GB_BASE_API bool GbQueue_IsEmpty(const GbQueue *queue);

/* Peek at the next element without removing it. */
GB_BASE_API void *GbQueue_Head(const GbQueue *queue);

/* Enqueue at the tail. */
GB_BASE_API bool GbQueue_Push(GbQueue *queue, void *data);

/* Dequeue the head element; the data stays owned by the caller. */
GB_BASE_API void *GbQueue_Pop(GbQueue *queue);

/* Drop every element, invoking the list delete listener for each. */
GB_BASE_API void GbQueue_Clear(GbQueue *queue);

GB_END_DECLS

#endif /* GB_BASE_TINY_QUEUE_H */
