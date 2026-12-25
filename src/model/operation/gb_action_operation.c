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
#include <gbcore/model/operation/gb_action_operation.h>

static GbRet GbActionOperation_CopyArguments(GbList *dst, const GbList *src)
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

GbActionOperation * GbActionOperation_New(void)
{
    GbActionOperation *thiz = NULL;

    do
    {
        thiz = (GbActionOperation *)gb_malloc(sizeof(GbActionOperation));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbActionOperation_Construct(thiz)))
        {
            GbActionOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbActionOperation_Delete(GbActionOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbActionOperation_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbActionOperation_Construct(GbActionOperation *thiz)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    memset(thiz, 0, sizeof(GbActionOperation));

    do
    {
        GbList_Construct(&thiz->in);
        ret = GbArgumentOperations_SetDeleteListener(&thiz->in);
        if (GB_RET_FAILED(ret))
        {
            break;
        }

        GbList_Construct(&thiz->out);
        ret = GbArgumentOperations_SetDeleteListener(&thiz->out);
        if (GB_RET_FAILED(ret))
        {
            break;
        }
    } while (false);

    return ret;
}

void GbActionOperation_Dispose(GbActionOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbList_Dispose(&thiz->in);
    GbList_Dispose(&thiz->out);
}

GbRet GbActionOperation_Copy(GbActionOperation *dst, GbActionOperation *src)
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

        strncpy(dst->aid.did, src->aid.did, GB_MODEL_DEVICE_ID_LENGTH);
        dst->aid.siid = src->aid.siid;
        dst->aid.iid = src->aid.iid;
        dst->status = src->status;
        dst->argumentsCompact = src->argumentsCompact;

        GbList_RemoveAll(&dst->in);
        GbList_RemoveAll(&dst->out);

        ret = GbActionOperation_CopyArguments(&dst->in, &src->in);
        if (GB_RET_FAILED(ret))
        {
            break;
        }

        ret = GbActionOperation_CopyArguments(&dst->out, &src->out);
        if (GB_RET_FAILED(ret))
        {
            break;
        }
    } while (false);

    return ret;
}

GbArgumentOperation * GbActionOperation_GetIn(GbActionOperation *thiz, uint16_t piid)
{
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    size = GbList_GetSize(&thiz->in);
    for (i = 0; i < size; ++i)
    {
        GbArgumentOperation *operation = (GbArgumentOperation *) GbList_GetAt(&thiz->in, i);

        if (operation != NULL && operation->piid == piid)
        {
            return operation;
        }
    }

    return NULL;
}

GbArgumentOperation * GbActionOperation_GetOut(GbActionOperation *thiz, uint16_t piid)
{
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    size = GbList_GetSize(&thiz->out);
    for (i = 0; i < size; ++i)
    {
        GbArgumentOperation *operation = (GbArgumentOperation *) GbList_GetAt(&thiz->out, i);

        if (operation != NULL && operation->piid == piid)
        {
            return operation;
        }
    }

    return NULL;
}

static GbArgumentOperation * GbActionOperation_Ensure(GbList *operations, uint16_t piid)
{
    GbArgumentOperation *operation = NULL;
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(operations, NULL);

    size = GbList_GetSize(operations);
    for (i = 0; i < size; ++i)
    {
        operation = (GbArgumentOperation *) GbList_GetAt(operations, i);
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

    if (GbList_AddTail(operations, operation) == NULL)
    {
        GbArgumentOperation_Delete(operation);
        return NULL;
    }

    return operation;
}

GbArgumentOperation * GbActionOperation_EnsureIn(GbActionOperation *thiz, uint16_t piid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    return GbActionOperation_Ensure(&thiz->in, piid);
}

GbArgumentOperation * GbActionOperation_EnsureOut(GbActionOperation *thiz, uint16_t piid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    return GbActionOperation_Ensure(&thiz->out, piid);
}
