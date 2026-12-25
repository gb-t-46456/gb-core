/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/operation/gb_event_operation.h>

static GbRet GbEventOperation_CopyArguments(GbList *dst, const GbList *src)
{
    uint32_t size = 0;
    uint32_t i = 0;
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(dst, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(src, GB_BASE_RET_E_NULL_PTR);

    size = GbList_GetSize(src);
    for (i = 0; i < size; ++i)
    {
        const GbArgumentOperation *srcOperation = (const GbArgumentOperation *) GbList_GetAt(src, i);
        GbArgumentOperation *dstOperation = NULL;

        if (srcOperation == NULL)
        {
            continue;
        }

        dstOperation = GbArgumentOperation_CopyFrom(srcOperation);
        if (dstOperation == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        if (GbList_AddTail(dst, dstOperation) == NULL)
        {
            GbArgumentOperation_Delete(dstOperation);
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }
    }

    return ret;
}

GbEventOperation * GbEventOperation_New(void)
{
    GbEventOperation *thiz = NULL;

    do
    {
        thiz = (GbEventOperation *)gb_malloc(sizeof(GbEventOperation));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbEventOperation_Construct(thiz)))
        {
            GbEventOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbEventOperation_Delete(GbEventOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbEventOperation_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbEventOperation_Construct(GbEventOperation *thiz)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    memset(thiz, 0, sizeof(GbEventOperation));

    GbList_Construct(&thiz->arguments);
    ret = GbArgumentOperations_SetDeleteListener(&thiz->arguments);

    return ret;
}

void GbEventOperation_Dispose(GbEventOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbList_Dispose(&thiz->arguments);
}

GbEventOperation * GbEventOperation_CopyFrom(GbEventOperation *other)
{
    GbEventOperation *thiz = NULL;

    GB_RETURN_VAL_IF_FAIL(other, NULL);

    do
    {
        thiz = GbEventOperation_New();
        if (thiz == NULL)
        {
            break;
        }

        if (GB_RET_FAILED(GbEventOperation_Copy(thiz, other)))
        {
            GbEventOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbRet GbEventOperation_Copy(GbEventOperation *dst, GbEventOperation *src)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(dst, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(src, GB_BASE_RET_E_NULL_PTR);

    do
    {
        if (src == dst)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        strncpy(dst->eid.did, src->eid.did, GB_MODEL_DEVICE_ID_LENGTH);
        dst->eid.siid = src->eid.siid;
        dst->eid.iid = src->eid.iid;
        dst->status = src->status;
        dst->argumentsCompact = src->argumentsCompact;

        GbList_RemoveAll(&dst->arguments);

        ret = GbEventOperation_CopyArguments(&dst->arguments, &src->arguments);
        if (GB_RET_FAILED(ret))
        {
            break;
        }
    } while (false);

    return ret;
}

GbArgumentOperation * GbEventOperation_GetArgument(GbEventOperation *thiz, uint16_t piid)
{
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    size = GbList_GetSize(&thiz->arguments);
    for (i = 0; i < size; ++i)
    {
        GbArgumentOperation *operation = (GbArgumentOperation *) GbList_GetAt(&thiz->arguments, i);

        if (operation != NULL && operation->piid == piid)
        {
            return operation;
        }
    }

    return NULL;
}

GbArgumentOperation * GbEventOperation_EnsureArgument(GbEventOperation *thiz, uint16_t piid)
{
    GbArgumentOperation *operation = NULL;
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    size = GbList_GetSize(&thiz->arguments);
    for (i = 0; i < size; ++i)
    {
        operation = (GbArgumentOperation *) GbList_GetAt(&thiz->arguments, i);
        if (operation != NULL && operation->piid == piid)
        {
            return operation;
        }
    }

    operation = GbArgumentOperation_New(piid);
    if (operation == NULL)
    {
        return NULL;
    }

    if (GbList_AddTail(&thiz->arguments, operation) == NULL)
    {
        GbArgumentOperation_Delete(operation);
        return NULL;
    }

    return operation;
}
