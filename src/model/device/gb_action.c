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
#include <gbcore/model/device/gb_action.h>
#include <gbcore/model/device/gb_property.h>
#include <gbcore/model/device/gb_argument.h>
#include <gbcore/model/device/gb_service.h>

static GbRet GbAction_Construct(GbAction *thiz, uint16_t iid);

static void GbAction_Dispose(GbAction *thiz);

static void in_release_handler(void *data, void *ctx)
{
    (void) ctx;

    GbArgument_Delete(data);
}

static void out_release_handler(void *data, void *ctx)
{
    (void) ctx;

    GbArgument_Delete(data);
}

GbAction* GbAction_New(uint16_t iid)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = (GbAction *)gb_malloc(sizeof(GbAction));
        if (thiz == NULL)
        {
            GB_BASE_LOG_ERROR("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbAction_Construct(thiz, iid)))
        {
            GbAction_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbAction* GbAction_NewInstance(uint16_t iid, const char *ns, const char *name, uint32_t uuid, const char *vendor)
{
    GbAction * thiz = NULL;

    do
    {
        thiz = GbAction_New(iid);
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("GbAction_New FAILED");
            break;
        }

        if (GB_RET_FAILED(GbUrn_Set(&thiz->type, ns, GB_MODEL_URN_ACTION, name, uuid, vendor)))
        {
            GbAction_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

static GbRet GbAction_Construct(GbAction *thiz, uint16_t iid)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do
    {
        memset(thiz, 0, sizeof(GbAction));
        thiz->iid = iid;

        ret = GbUrn_Construct(&thiz->type);
        if (GB_RET_FAILED(ret))
        {
            GB_BASE_LOG_DEBUG("GbUrn_Construct FAILED: %s", GbRet_GetDescription( ret));
            break;
        }

        GbList_Construct(&thiz->in);
        GbList_SetDeleteListener(&thiz->in, in_release_handler, thiz);

        GbList_Construct(&thiz->out);
        GbList_SetDeleteListener(&thiz->out, out_release_handler, thiz);
    } while (false);

    return ret;
}

static void GbAction_Dispose(GbAction *thiz)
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
    GbList_Dispose(&thiz->in);
    GbList_Dispose(&thiz->out);
}


static void GbAction_set_string(char **dst, const char *value)
{
    if (*dst != NULL) {
        gb_free(*dst);
        *dst = NULL;
    }
    if (value != NULL && value[0] != '\0') {
        *dst = gb_strdup(value);
    }
}

void GbAction_SetTypeUrn(GbAction *thiz, const char *type_urn)
{
    GB_RETURN_IF_FAIL(thiz);
    GbAction_set_string(&thiz->type_urn, type_urn);
}

void GbAction_SetDescription(GbAction *thiz, const char *description)
{
    GB_RETURN_IF_FAIL(thiz);
    GbAction_set_string(&thiz->description, description);
}

void GbAction_Delete(GbAction *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GB_BASE_LOG_DEBUG("GbAction_Delete (iid: %d)", thiz->iid);

    GbAction_Dispose(thiz);
    gb_free(thiz);
}

static GbRet GbAction_AddArgument(GbAction *thiz, GbList *arguments, uint16_t iid, uint16_t min, uint16_t max)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(arguments, GB_BASE_RET_E_NULL_PTR);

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

        if (GbList_AddTail(arguments, argument) == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            GbArgument_Delete(argument);
            break;
        }
    } while(false);

    return ret;
}

GbRet GbAction_InAdd(GbAction *thiz, uint16_t iid)
{
    return GbAction_InAddEx(thiz, iid, 1, 1);
}

GbRet GbAction_InAddEx(GbAction *thiz, uint16_t iid, uint16_t min, uint16_t max)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    return GbAction_AddArgument(thiz, &thiz->in, iid, min, max);
}

GbRet GbAction_OutAdd(GbAction *thiz, uint16_t iid)
{
    return GbAction_OutAddEx(thiz, iid, 1, 1);
}

GbRet GbAction_OutAddEx(GbAction *thiz, uint16_t iid, uint16_t min, uint16_t max)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    return GbAction_AddArgument(thiz, &thiz->out, iid, min, max);
}

static GbRet GbAction_CheckArguments(GbAction *thiz,
                                          GbList *definitions,
                                          GbActionOperation *o,
                                          bool in,
                                          int missingStatus,
                                          int invalidStatus)
{
    uint32_t size = 0;
    uint32_t i = 0;
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(definitions, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(o, GB_BASE_RET_E_NULL_PTR);

    size = GbList_GetSize(definitions);
    for (i = 0; i < size; ++i)
    {
        GbArgument *argument = (GbArgument *) GbList_GetAt(definitions, i);
        GbArgumentOperation *operation = NULL;
        GbProperty *property = NULL;
        uint32_t count = 0;
        uint32_t j = 0;

        if (argument == NULL)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        operation = in ? GbActionOperation_GetIn(o, argument->iid) : GbActionOperation_GetOut(o, argument->iid);
        property = GbService_GetProperty(thiz->service, argument->iid);

        if (property == NULL)
        {
            GB_BASE_LOG_ERROR("property not found: %u", (unsigned int) argument->iid);
            o->status = missingStatus;
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        if (operation == NULL)
        {
            if (argument->minRepeat > 0)
            {
                GB_BASE_LOG_ERROR("argument missing: %u", (unsigned int) argument->iid);
                o->status = missingStatus;
                ret = GB_BASE_RET_E_PARAM_INVALID;
                break;
            }

            continue;
        }

        count = GbJsonArray_GetSize(&operation->values);
        if (count < (uint32_t) argument->minRepeat || count > (uint32_t) argument->maxRepeat)
        {
            GB_BASE_LOG_ERROR("argument count invalid: %u, count: %u, expected: [%u, %u]",
                           (unsigned int) argument->iid,
                           (unsigned int) count,
                           (unsigned int) argument->minRepeat,
                           (unsigned int) argument->maxRepeat);
            o->status = missingStatus;
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        for (j = 0; j < count; ++j)
        {
            GbJsonValue *value = GbJsonArray_GetValue(&operation->values, j);

            if (! GbProperty_CheckValue(property, value))
            {
                GB_BASE_LOG_ERROR("argument value invalid: %u", (unsigned int) argument->iid);
                o->status = invalidStatus;
                ret = GB_BASE_RET_E_PARAM_INVALID;
                break;
            }
        }

        if (GB_RET_FAILED(ret))
        {
            break;
        }
    }

    return ret;
}

void GbAction_TryInvoke(GbAction *thiz, GbActionOperation *o)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    if (GB_RET_FAILED(GbAction_CheckArguments(thiz,
                                         &thiz->in,
                                         o,
                                         true,
                                         GB_MODEL_STATUS_ACTION_IN_ERROR,
                                         GB_MODEL_STATUS_ACTION_IN_VALUE_INVALID)))
    {
        GB_BASE_LOG_ERROR("action in invalid");
    }
}

void GbAction_CheckResult(GbAction *thiz, GbActionOperation *o)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    if (GB_RET_FAILED(GbAction_CheckArguments(thiz,
                                         &thiz->out,
                                         o,
                                         false,
                                         GB_MODEL_STATUS_ACTION_OUT_ERROR,
                                         GB_MODEL_STATUS_ACTION_OUT_VALUE_INVALID)))
    {
        GB_BASE_LOG_ERROR("action out invalid");
    }
}
