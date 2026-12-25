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
#include <gbcore/model/device/gb_device.h>
#include <gbcore/model/device/gb_service.h>

static void service_release_handler(void *data, void *ctx)
{
    (void) ctx;

    GbService_Delete((GbService *)data);
}

GbDevice* GbDevice_New(void)
{
    GbDevice *thiz = NULL;

    do
    {
        thiz = (GbDevice *)gb_malloc(sizeof(GbDevice));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbDevice_Construct(thiz)))
        {
            GbDevice_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbRet GbDevice_Construct(GbDevice *thiz)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do
    {
        memset(thiz, 0, sizeof(GbDevice));

        GbList_Construct(&thiz->services);
        GbList_SetDeleteListener(&thiz->services, service_release_handler, thiz);
    } while (false);

    return ret;
}

void GbDevice_Dispose(GbDevice *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbList_Dispose(&thiz->services);
}

void GbDevice_Delete(GbDevice *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbDevice_Dispose(thiz);
    gb_free(thiz);
}
