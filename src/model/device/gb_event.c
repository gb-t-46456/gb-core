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
#include <gbcore/model/device/gb_status.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/model/device/gb_event.h>
#include <gbcore/model/device/gb_property.h>
#include <gbcore/model/device/gb_argument.h>
#include <gbcore/model/device/gb_service.h>

static GbRet GbEvent_Construct(GbEvent *thiz, uint16_t iid);

static void GbEvent_Dispose(GbEvent *thiz);

static void on_argument_delete(void *data, void *ctx)
{
    (void) ctx;

    GbArgument_Delete(data);
}

GbEvent* GbEvent_New(uint16_t iid)
{
    GbEvent *thiz = NULL;

    do
    {
        thiz = (GbEvent *)gb_malloc(sizeof(GbEvent));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbEvent_Construct(thiz, iid)))
        {
            GbEvent_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbEvent* GbEvent_NewInstance(uint16_t iid, const char *ns, const char *name, uint32_t uuid, const char *vendor)
{
    GbEvent * thiz = NULL;

    do
    {
        thiz = GbEvent_New(iid);
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("GbEvent_New FAILED");
            break;
        }

        if (GB_RET_FAILED(GbUrn_Set(&thiz->type, ns, GB_MODEL_URN_EVENT, name, uuid, vendor)))
        {
            GbEvent_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

static GbRet GbEvent_Construct(GbEvent *thiz, uint16_t iid)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do
    {
        memset(thiz, 0, sizeof(GbEvent));
        thiz->iid = iid;

        ret = GbUrn_Construct(&thiz->type);
        if (GB_RET_FAILED(ret))
        {
            GB_BASE_LOG_DEBUG("GbUrn_Construct FAILED: %s", GbRet_GetDescription( ret));
            break;
        }

        GbList_Construct(&thiz->arguments);
        GbList_SetDeleteListener(&thiz->arguments, on_argument_delete, thiz);
    } while (false);

    return ret;
}

static void GbEvent_Dispose(GbEvent *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbUrn_Dispose(&thiz->type);
    if (thiz->type_urn != NULL) {
        gb_free(thiz->type_urn);
        thiz->type_urn = NULL;
    }
    if (thiz->description != NULL) {
        gb_free(thiz->description);
        thiz->description = NULL;
    }
    GbList_Dispose(&thiz->arguments);
}


static void GbEvent_set_string(char **dst, const char *value)
{
    if (*dst != NULL) {
        gb_free(*dst);
        *dst = NULL;
    }
    if (value != NULL && value[0] != '\0') {
        *dst = gb_strdup(value);
    }
}

void GbEvent_SetTypeUrn(GbEvent *thiz, const char *type_urn)
{
    GB_RETURN_IF_FAIL(thiz);
    GbEvent_set_string(&thiz->type_urn, type_urn);
}

void GbEvent_SetDescription(GbEvent *thiz, const char *description)
{
    GB_RETURN_IF_FAIL(thiz);
    GbEvent_set_string(&thiz->description, description);
}

void GbEvent_Delete(GbEvent *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GB_BASE_LOG_DEBUG("GbEvent_Delete (iid: %d)", thiz->iid);

    GbEvent_Dispose(thiz);
    gb_free(thiz);
}

GbRet GbEvent_ArgumentAdd(GbEvent *thiz, uint16_t iid)
{
    return GbEvent_ArgumentAddEx(thiz, iid, 1, 1);
}

GbRet GbEvent_ArgumentAddEx(GbEvent *thiz, uint16_t iid, uint16_t min, uint16_t max)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do
    {
        GbArgument * argument = NULL;

        if (min > max)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        argument = GbArgument_NewValue(iid);
        if (argument == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        argument->minRepeat = min;
        argument->maxRepeat = max;

        if (GbList_AddTail(&thiz->arguments, argument) == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            GbArgument_Delete(argument);
            break;
        }
    } while(false);

    return ret;
}

void GbEvent_TryProduce(GbEvent *thiz, GbEventOperation *o)
{
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    size = GbList_GetSize(&thiz->arguments);
    for (i = 0; i < size; ++i)
    {
        GbArgument *argument = (GbArgument *) GbList_GetAt(&thiz->arguments, i);
        GbArgumentOperation *operation = NULL;
        GbProperty *property = NULL;
        uint32_t count = 0;
        uint32_t j = 0;

        if (argument == NULL)
        {
            o->status = GB_MODEL_STATUS_EVENT_ARGUMENTS_ERROR;
            break;
        }

        operation = GbEventOperation_GetArgument(o, argument->iid);
        property = GbService_GetProperty(thiz->service, argument->iid);

        if (property == NULL)
        {
            GB_BASE_LOG_ERROR("property not found: %u", (unsigned int) argument->iid);
            o->status = GB_MODEL_STATUS_EVENT_ARGUMENTS_ERROR;
            break;
        }

        if (operation == NULL)
        {
            if (argument->minRepeat > 0)
            {
                GB_BASE_LOG_ERROR("event argument missing: %u", (unsigned int) argument->iid);
                o->status = GB_MODEL_STATUS_EVENT_ARGUMENTS_ERROR;
                break;
            }

            continue;
        }

        count = GbJsonArray_GetSize(&operation->values);
        if (count < (uint32_t) argument->minRepeat || count > (uint32_t) argument->maxRepeat)
        {
            GB_BASE_LOG_ERROR("event argument count invalid: %u, count: %u, expected: [%u, %u]",
                           (unsigned int) argument->iid,
                           (unsigned int) count,
                           (unsigned int) argument->minRepeat,
                           (unsigned int) argument->maxRepeat);
            o->status = GB_MODEL_STATUS_EVENT_ARGUMENTS_ERROR;
            break;
        }

        for (j = 0; j < count; ++j)
        {
            GbJsonValue *value = GbJsonArray_GetValue(&operation->values, j);

            if (! GbProperty_CheckValue(property, value))
            {
                GB_BASE_LOG_ERROR("event argument value invalid: %u", (unsigned int) argument->iid);
                o->status = GB_MODEL_STATUS_EVENT_ARGUMENTS_VALUE_ERROR;
                break;
            }
        }

        if (o->status == GB_MODEL_STATUS_EVENT_ARGUMENTS_VALUE_ERROR)
        {
            break;
        }
    }
}
