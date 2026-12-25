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
#include <gbcore/model/operation/gb_property_operations.h>
#include <gbcore/model/operation/gb_property_operation.h>

static void OnPropertyOperationDelete(void *data, void *ctx)
{
    (void) ctx;

    GbPropertyOperation_Delete((GbPropertyOperation *) data);
}

GbPropertyOperations * GbPropertyOperations_New(void)
{
    GbPropertyOperations *thiz = NULL;

    do
    {
        thiz = (GbPropertyOperations *)gb_malloc(sizeof(GbPropertyOperations));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbPropertyOperations_Construct(thiz)))
        {
            GbPropertyOperations_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbPropertyOperations_Delete(GbPropertyOperations *thiz)
{
    GbPropertyOperations_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbPropertyOperations_Construct(GbPropertyOperations *thiz)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    GbList_Construct(&thiz->properties);
    GbList_SetDeleteListener(&thiz->properties, OnPropertyOperationDelete, NULL);

    return GB_BASE_RET_OK;
}

void GbPropertyOperations_Dispose(GbPropertyOperations *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbList_Dispose(&thiz->properties);
}

GbRet GbPropertyOperations_Copy(GbPropertyOperations *dst, GbPropertyOperations *src)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(dst, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(src, GB_BASE_RET_E_NULL_PTR);

    if (src != dst)
    {
        for (uint32_t i = 0; i < src->properties.size; ++i)
        {
            GbPropertyOperation * o = (GbPropertyOperation *) GbList_GetAt(&src->properties, i);
            GbPropertyOperation * newOperation = GbPropertyOperation_CopyFrom(o);
            if (newOperation == NULL)
            {
                ret = GB_BASE_RET_E_NO_MEMORY;
                break;
            }

            if (GbList_AddTail(&dst->properties, newOperation) == NULL)
            {
                ret = GB_BASE_RET_E_NO_MEMORY;
                break;
            }
        }
    }

    return ret;
}
