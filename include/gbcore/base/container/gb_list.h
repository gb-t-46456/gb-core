/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_LIST_H
#define GB_BASE_TINY_LIST_H

#include <gbcore/base/ret/gb_ret.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

typedef struct GbListNode
{
    struct GbListNode *prev;
    struct GbListNode *next;
    void *data;
} GbListNode;

/* Called with the item data when the list drops it (Dispose/RemoveAll).
 * The listener is responsible for freeing the data itself. */
typedef void (*GbListDeleteListener)(void *data, void *context);

/* Return false to stop the traversal. */
typedef bool (*GbListVisitor)(void *data, void *context);

typedef struct
{
    uint32_t size;
    GbListNode *first;
    GbListNode *last;
    GbListDeleteListener delete_listener;
    void *context;
} GbList;

GB_BASE_API void GbList_Construct(GbList *list);
GB_BASE_API void GbList_Dispose(GbList *list);
GB_BASE_API GbList *GbList_New(void);
GB_BASE_API void GbList_Delete(GbList *list);

/* Install a listener invoked for every item the list drops. */
GB_BASE_API void GbList_SetDeleteListener(GbList *list,
                                             GbListDeleteListener listener,
                                             void *context);

GB_BASE_API uint32_t GbList_GetSize(const GbList *list);
GB_BASE_API bool GbList_IsEmpty(const GbList *list);

GB_BASE_API void *GbList_GetHead(const GbList *list);
GB_BASE_API void *GbList_GetTail(const GbList *list);

/* Insert data and return the new node, or NULL on allocation failure. */
GB_BASE_API GbListNode *GbList_AddHead(GbList *list, void *data);
GB_BASE_API GbListNode *GbList_AddTail(GbList *list, void *data);

GB_BASE_API GbListNode *GbList_InsertAfter(GbList *list, GbListNode *node, void *data);
GB_BASE_API GbListNode *GbList_InsertBefore(GbList *list, GbListNode *node, void *data);

/* Unlink and free the node; the data is returned and stays owned by the
 * caller. */
GB_BASE_API void *GbList_RemoveHead(GbList *list);
GB_BASE_API void *GbList_RemoveTail(GbList *list);

/* Drop every node, invoking the delete listener for each item. */
GB_BASE_API void GbList_RemoveAll(GbList *list);

GB_BASE_API GbListNode *GbList_GetHeadPosition(const GbList *list);
GB_BASE_API GbListNode *GbList_GetTailPosition(const GbList *list);
GB_BASE_API GbListNode *GbList_GetNext(const GbListNode *node);
GB_BASE_API GbListNode *GbList_GetPrev(const GbListNode *node);

/* Indexed access, 0 based.  Returns NULL when out of range. */
GB_BASE_API GbListNode *GbList_GetPositionAt(const GbList *list, uint32_t index);
GB_BASE_API void *GbList_GetAt(const GbList *list, uint32_t index);

/* Replace the data at index; returns false when out of range.  The replaced
 * data is returned through old_data when old_data is not NULL. */
GB_BASE_API bool GbList_SetAt(GbList *list, uint32_t index, void *data, void **old_data);

/* Unlink and free the node at index; the data is returned and stays owned by
 * the caller. */
GB_BASE_API void *GbList_RemoveAt(GbList *list, uint32_t index);

/* Remove the first node holding data (pointer identity), returning its data
 * or NULL when not present. */
GB_BASE_API void *GbList_Remove(GbList *list, const void *data);

/* Visit every item.  The list must not be structurally modified from the
 * visitor. */
GB_BASE_API void GbList_Foreach(GbList *list, GbListVisitor visitor, void *context);

GB_END_DECLS

#endif /* GB_BASE_TINY_LIST_H */
