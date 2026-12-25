/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/log/gb_log.h>
#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/model/device/gb_argument.h>

static GbRet GbArgument_Construct(GbArgument *thiz, uint16_t iid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    thiz->iid = iid;
    thiz->minRepeat = 1;
    thiz->maxRepeat = 1;

    return GB_BASE_RET_OK;
}

static void GbArgument_Dispose(GbArgument *thiz)
{
    GB_RETURN_IF_FAIL(thiz);
}

GbArgument* GbArgument_NewValue(uint16_t iid)
{
    GbArgument *thiz = NULL;

    do
    {
        thiz = (GbArgument *)gb_malloc(sizeof(GbArgument));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbArgument_Construct(thiz, iid)))
        {
            GbArgument_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbArgument* GbArgument_New(void)
{
    return GbArgument_NewValue(0);
}

void GbArgument_Delete(GbArgument *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbArgument_Dispose(thiz);
    gb_free(thiz);
}
