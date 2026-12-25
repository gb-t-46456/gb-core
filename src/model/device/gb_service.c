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
#include <gbcore/model/device/gb_service.h>
#include <gbcore/model/device/gb_property.h>
#include <gbcore/model/device/gb_action.h>
#include <gbcore/model/device/gb_event.h>

static GbRet GbService_Construct(GbService *thiz, uint16_t iid);

static void GbService_Dispose(GbService *thiz);

static void property_release_handler(void *data, void *ctx)
{
    (void) ctx;

    GbProperty_Delete((GbProperty *) data);
}

static void action_release_handler(void *data, void *ctx)
{
    (void) ctx;

    GbAction_Delete((GbAction *) data);
}

static void event_release_handler(void *data, void *ctx)
{
    (void) ctx;

    GbEvent_Delete((GbEvent *) data);
}

GbService* GbService_New(uint16_t iid)
{
    GbService *thiz = NULL;

    do
    {
        thiz = (GbService *) gb_malloc(sizeof(GbService));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbService_Construct(thiz, iid)))
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbService* GbService_NewInstance(uint16_t iid, const char *ns, const char *name, uint32_t uuid, const char *vendor)
{
    GbService * thiz = NULL;

    do
    {
        thiz = GbService_New(iid);
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("GbService_New FAILED");
            break;
        }

        if (GB_RET_FAILED(GbUrn_Set(&thiz->type, ns, GB_MODEL_URN_SERVICE, name, uuid, vendor)))
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

static GbRet GbService_Construct(GbService *thiz, uint16_t iid)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do
    {
        memset(thiz, 0, sizeof(GbService));
        thiz->iid = iid;

        ret = GbUrn_Construct(&thiz->type);
        if (GB_RET_FAILED(ret))
        {
            GB_BASE_LOG_DEBUG("GbUrn_Construct FAILED: %s", GbRet_GetDescription(ret));
            break;
        }

        /**
         * Properties
         */
        GbList_Construct(&thiz->properties);
        GbList_SetDeleteListener(&thiz->properties, property_release_handler, thiz);

        /**
         * Actions
         */
        GbList_Construct(&thiz->actions);
        GbList_SetDeleteListener(&thiz->actions, action_release_handler, thiz);

        /**
         * Events
         */
        GbList_Construct(&thiz->events);
        GbList_SetDeleteListener(&thiz->events, event_release_handler, thiz);
    } while (false);

    return ret;
}

static void GbService_Dispose(GbService *thiz)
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
    GbList_Dispose(&thiz->properties);
    GbList_Dispose(&thiz->actions);
    GbList_Dispose(&thiz->events);
}


static void GbService_set_string(char **dst, const char *value)
{
    if (*dst != NULL) {
        gb_free(*dst);
        *dst = NULL;
    }
    if (value != NULL && value[0] != '\0') {
        *dst = gb_strdup(value);
    }
}

void GbService_SetTypeUrn(GbService *thiz, const char *type_urn)
{
    GB_RETURN_IF_FAIL(thiz);
    GbService_set_string(&thiz->type_urn, type_urn);
}

void GbService_SetDescription(GbService *thiz, const char *description)
{
    GB_RETURN_IF_FAIL(thiz);
    GbService_set_string(&thiz->description, description);
}

void GbService_Delete(GbService *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GB_BASE_LOG_DEBUG("GbService_Delete (iid: %d)", thiz->iid);

    GbService_Dispose(thiz);
    gb_free(thiz);
}

GbProperty *GbService_GetProperty(GbService *thiz, uint16_t iid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    for (uint32_t i = 0; i < thiz->properties.size; ++i)
    {
        GbProperty *p = (GbProperty *) GbList_GetAt(&thiz->properties, i);
        if (p->iid == iid)
        {
            return p;
        }
    }

    return NULL;
}

GbAction *GbService_GetAction(GbService *thiz, uint16_t iid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    for (uint32_t i = 0; i < thiz->actions.size; ++i)
    {
        GbAction *a = (GbAction *) GbList_GetAt(&thiz->actions, i);
        if (a->iid == iid)
        {
            return a;
        }
    }

    return NULL;
}

GbEvent *GbService_GetEvent(GbService *thiz, uint16_t iid)
{
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    for (uint32_t i = 0; i < thiz->events.size; ++i)
    {
        GbEvent *e = (GbEvent *) GbList_GetAt(&thiz->events, i);
        if (e->iid == iid)
        {
            return e;
        }
    }

    return NULL;
}

bool GbService_CheckValue(GbService *thiz, GbPropertyOperation * o)
{
    GbProperty *property = NULL;

    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(o, false);

    property = GbService_GetProperty(thiz, o->pid.iid);
    if (property == NULL)
    {
        return false;
    }

    return GbProperty_CheckValue(property, o->value);
}

bool GbService_CheckResult(GbService *thiz, GbActionOperation * o)
{
    GbAction *action = NULL;

    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(o, false);

    action = GbService_GetAction(thiz, o->aid.iid);
    if (action != NULL)
    {
        GbAction_CheckResult(action, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_ACTION_NOT_FOUND;
    }

    return true;
}

void GbService_TryRead(GbService *thiz, GbPropertyOperation *o)
{
    GbProperty *property = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    property = GbService_GetProperty(thiz, o->pid.iid);
    if (property != NULL)
    {
        GbProperty_TryRead(property, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
    }
}

void GbService_TryWrite(GbService *thiz, GbPropertyOperation *o)
{
    GbProperty *property = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    property = GbService_GetProperty(thiz, o->pid.iid);
    if (property != NULL)
    {
        GbProperty_TryWrite(property, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
    }
}

void GbService_TryInvoke(GbService *thiz, GbActionOperation *o)
{
    GbAction *action = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    action = GbService_GetAction(thiz, o->aid.iid);
    if (action != NULL)
    {
        action->service = thiz;
        GbAction_TryInvoke(action, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_ACTION_NOT_FOUND;
    }
}

void GbService_TryChange(GbService *thiz, GbPropertyOperation *o, bool save)
{
    GbProperty *property = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    property = GbService_GetProperty(thiz, o->pid.iid);
    if (property != NULL)
    {
        GbProperty_TryChange(property, o, save);
    }
    else
    {
        o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
    }
}

void GbService_TryProduce(GbService *thiz, GbEventOperation *o)
{
    GbEvent *event = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    event = GbService_GetEvent(thiz, o->eid.iid);
    if (event != NULL)
    {
        event->service = thiz;
        GbEvent_TryProduce(event, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_EVENT_NOT_FOUND;
    }
}
