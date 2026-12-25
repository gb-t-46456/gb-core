/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/operation/gb_action_operations.h>
#include <gbcore/model/operation/gb_action_operation.h>

static void OnActionOperationDelete(void *data, void *ctx)
{
    (void) ctx;

    GbActionOperation_Delete((GbActionOperation *) data);
}

GbActionOperations * GbActionOperations_New(void)
{
    GbActionOperations *thiz = NULL;

    do
    {
        thiz = (GbActionOperations *)gb_malloc(sizeof(GbActionOperations));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbActionOperations_Construct(thiz)))
        {
            GbActionOperations_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbActionOperations_Delete(GbActionOperations *thiz)
{
    GbActionOperations_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbActionOperations_Construct(GbActionOperations *thiz)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    GbList_Construct(&thiz->actions);
    GbList_SetDeleteListener(&thiz->actions, OnActionOperationDelete, NULL);

    return GB_BASE_RET_OK;
}

void GbActionOperations_Dispose(GbActionOperations *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbList_Dispose(&thiz->actions);
}

GbRet GbActionOperations_Copy(GbActionOperations *dst, GbActionOperations *src)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(dst, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(src, GB_BASE_RET_E_NULL_PTR);

    if (src != dst)
    {
        for (uint32_t i = 0; i < src->actions.size; ++i)
        {
            GbActionOperation * o = (GbActionOperation *) GbList_GetAt(&src->actions, i);
            GbActionOperation * newOperation = GbActionOperation_New();
            if (newOperation == NULL)
            {
                ret = GB_BASE_RET_E_NO_MEMORY;
                break;
            }

            if (GB_RET_FAILED(GbActionOperation_Copy(newOperation, o)))
            {
                GbActionOperation_Delete(newOperation);
                ret = GB_BASE_RET_E_NO_MEMORY;
                break;
            }

            if (GbList_AddTail(&dst->actions, newOperation) == NULL)
            {
                GbActionOperation_Delete(newOperation);
                ret = GB_BASE_RET_E_NO_MEMORY;
                break;
            }
        }
    }

    return ret;
}