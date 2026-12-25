/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/container/gb_list.h>

static GbListNode *gb_list_make_node(void *data)
{
    GbListNode *node = (GbListNode *)gb_malloc(sizeof(GbListNode));

    if (node == NULL)
    {
        return NULL;
    }

    node->prev = NULL;
    node->next = NULL;
    node->data = data;
    return node;
}

static void gb_list_link_tail(GbList *list, GbListNode *node)
{
    node->prev = list->last;
    node->next = NULL;

    if (list->last != NULL)
    {
        list->last->next = node;
    }
    else
    {
        list->first = node;
    }

    list->last = node;
    ++list->size;
}

static void gb_list_unlink(GbList *list, GbListNode *node)
{
    if (node->prev != NULL)
    {
        node->prev->next = node->next;
    }
    else
    {
        list->first = node->next;
    }

    if (node->next != NULL)
    {
        node->next->prev = node->prev;
    }
    else
    {
        list->last = node->prev;
    }

    if (list->size > 0)
    {
        --list->size;
    }

    node->prev = NULL;
    node->next = NULL;
}

static GbListNode *gb_list_node_at(const GbList *list, uint32_t index)
{
    GbListNode *node = NULL;

    if (list == NULL || index >= list->size)
    {
        return NULL;
    }

    if (index <= list->size / 2U)
    {
        uint32_t i = 0;
        node = list->first;
        for (i = 0; i < index && node != NULL; ++i)
        {
            node = node->next;
        }
    }
    else
    {
        uint32_t i = list->size - 1U;
        node = list->last;
        while (i > index && node != NULL)
        {
            node = node->prev;
            --i;
        }
    }

    return node;
}

void GbList_Construct(GbList *list)
{
    if (list == NULL)
    {
        return;
    }

    list->size = 0;
    list->first = NULL;
    list->last = NULL;
    list->delete_listener = NULL;
    list->context = NULL;
}

void GbList_RemoveAll(GbList *list)
{
    GbListNode *node = NULL;

    if (list == NULL)
    {
        return;
    }

    node = list->first;
    while (node != NULL)
    {
        GbListNode *next = node->next;

        if (list->delete_listener != NULL)
        {
            list->delete_listener(node->data, list->context);
        }

        node->prev = NULL;
        node->next = NULL;
        gb_free(node);
        node = next;
    }

    list->first = NULL;
    list->last = NULL;
    list->size = 0;
}

void GbList_Dispose(GbList *list)
{
    if (list == NULL)
    {
        return;
    }

    GbList_RemoveAll(list);
    list->delete_listener = NULL;
    list->context = NULL;
}

GbList *GbList_New(void)
{
    GbList *list = (GbList *)gb_malloc(sizeof(GbList));

    if (list == NULL)
    {
        return NULL;
    }

    GbList_Construct(list);
    return list;
}

void GbList_Delete(GbList *list)
{
    if (list == NULL)
    {
        return;
    }

    GbList_Dispose(list);
    gb_free(list);
}

void GbList_SetDeleteListener(GbList *list, GbListDeleteListener listener, void *context)
{
    if (list == NULL)
    {
        return;
    }

    list->delete_listener = listener;
    list->context = context;
}

uint32_t GbList_GetSize(const GbList *list)
{
    return (list != NULL) ? list->size : 0U;
}

bool GbList_IsEmpty(const GbList *list)
{
    return (list == NULL) || (list->size == 0);
}

void *GbList_GetHead(const GbList *list)
{
    return (list != NULL && list->first != NULL) ? list->first->data : NULL;
}

void *GbList_GetTail(const GbList *list)
{
    return (list != NULL && list->last != NULL) ? list->last->data : NULL;
}

GbListNode *GbList_AddHead(GbList *list, void *data)
{
    GbListNode *node = NULL;

    GB_RETURN_VAL_IF_FAIL(list != NULL, NULL);

    node = gb_list_make_node(data);
    if (node == NULL)
    {
        return NULL;
    }

    node->prev = NULL;
    node->next = list->first;

    if (list->first != NULL)
    {
        list->first->prev = node;
    }
    else
    {
        list->last = node;
    }

    list->first = node;
    ++list->size;

    return node;
}

GbListNode *GbList_AddTail(GbList *list, void *data)
{
    GbListNode *node = NULL;

    GB_RETURN_VAL_IF_FAIL(list != NULL, NULL);

    node = gb_list_make_node(data);
    if (node == NULL)
    {
        return NULL;
    }

    gb_list_link_tail(list, node);
    return node;
}

GbListNode *GbList_InsertAfter(GbList *list, GbListNode *node, void *data)
{
    GbListNode *new_node = NULL;

    GB_RETURN_VAL_IF_FAIL(list != NULL, NULL);
    GB_RETURN_VAL_IF_FAIL(node != NULL, NULL);

    new_node = gb_list_make_node(data);
    if (new_node == NULL)
    {
        return NULL;
    }

    new_node->prev = node;
    new_node->next = node->next;

    if (node->next != NULL)
    {
        node->next->prev = new_node;
    }
    else
    {
        list->last = new_node;
    }

    node->next = new_node;
    ++list->size;

    return new_node;
}

GbListNode *GbList_InsertBefore(GbList *list, GbListNode *node, void *data)
{
    GbListNode *new_node = NULL;

    GB_RETURN_VAL_IF_FAIL(list != NULL, NULL);
    GB_RETURN_VAL_IF_FAIL(node != NULL, NULL);

    new_node = gb_list_make_node(data);
    if (new_node == NULL)
    {
        return NULL;
    }

    new_node->next = node;
    new_node->prev = node->prev;

    if (node->prev != NULL)
    {
        node->prev->next = new_node;
    }
    else
    {
        list->first = new_node;
    }

    node->prev = new_node;
    ++list->size;

    return new_node;
}

void *GbList_RemoveHead(GbList *list)
{
    GbListNode *node = NULL;
    void *data = NULL;

    if (list == NULL || list->first == NULL)
    {
        return NULL;
    }

    node = list->first;
    data = node->data;
    gb_list_unlink(list, node);
    gb_free(node);

    return data;
}

void *GbList_RemoveTail(GbList *list)
{
    GbListNode *node = NULL;
    void *data = NULL;

    if (list == NULL || list->last == NULL)
    {
        return NULL;
    }

    node = list->last;
    data = node->data;
    gb_list_unlink(list, node);
    gb_free(node);

    return data;
}

GbListNode *GbList_GetHeadPosition(const GbList *list)
{
    return (list != NULL) ? list->first : NULL;
}

GbListNode *GbList_GetTailPosition(const GbList *list)
{
    return (list != NULL) ? list->last : NULL;
}

GbListNode *GbList_GetNext(const GbListNode *node)
{
    return (node != NULL) ? node->next : NULL;
}

GbListNode *GbList_GetPrev(const GbListNode *node)
{
    return (node != NULL) ? node->prev : NULL;
}

GbListNode *GbList_GetPositionAt(const GbList *list, uint32_t index)
{
    return gb_list_node_at(list, index);
}

void *GbList_GetAt(const GbList *list, uint32_t index)
{
    GbListNode *node = gb_list_node_at(list, index);
    return (node != NULL) ? node->data : NULL;
}

bool GbList_SetAt(GbList *list, uint32_t index, void *data, void **old_data)
{
    GbListNode *node = gb_list_node_at(list, index);

    if (node == NULL)
    {
        return false;
    }

    if (old_data != NULL)
    {
        *old_data = node->data;
    }

    node->data = data;
    return true;
}

void *GbList_RemoveAt(GbList *list, uint32_t index)
{
    GbListNode *node = gb_list_node_at(list, index);
    void *data = NULL;

    if (node == NULL)
    {
        return NULL;
    }

    data = node->data;
    gb_list_unlink(list, node);
    gb_free(node);

    return data;
}

void *GbList_Remove(GbList *list, const void *data)
{
    GbListNode *node = NULL;

    if (list == NULL)
    {
        return NULL;
    }

    for (node = list->first; node != NULL; node = node->next)
    {
        if (node->data == data)
        {
            void *removed = node->data;
            gb_list_unlink(list, node);
            gb_free(node);
            return removed;
        }
    }

    return NULL;
}

void GbList_Foreach(GbList *list, GbListVisitor visitor, void *context)
{
    GbListNode *node = NULL;

    if (list == NULL || visitor == NULL)
    {
        return;
    }

    for (node = list->first; node != NULL; )
    {
        GbListNode *next = node->next;

        if (!visitor(node->data, context))
        {
            break;
        }

        node = next;
    }
}
