/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/device/gb_service.h>
#include <gbcore/model/device/gb_status.h>
#include <gbcore/model/product/gb_product_operator.h>

static GbService * GbProduct_GetService(GbProduct *thiz, uint16_t siid)
{
    for (uint32_t i = 0; i < thiz->device.services.size; ++i)
    {
        GbService *s = (GbService *) GbList_GetAt(&thiz->device.services, i);
        if (s->iid == siid)
        {
            return s;
        }
    }

    return NULL;
}

static void GbProduct_TryRead(GbProduct *thiz, GbPropertyOperation *o)
{
    GbService * service = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);
    service = GbProduct_GetService(thiz, o->pid.siid);
    if (service != NULL)
    {
        GbService_TryRead(service, o);
        if (o->status == GB_MODEL_STATUS_COMPLETED)
        {
            if (thiz->onGet != NULL)
            {
                thiz->onGet(o, thiz);
                GbService_CheckValue(service, o);
            }
            else
            {
                o->status = GB_MODEL_STATUS_INTERNAL_ERROR;
            }
        }
    }
    else
    {
        o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
    }
}

static void GbProduct_TryWrite(GbProduct *thiz, GbPropertyOperation *o)
{
    GbService * service = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);
    service = GbProduct_GetService(thiz, o->pid.siid);
    if (service != NULL)
    {
        GbService_TryWrite(service, o);
        if (o->status == GB_MODEL_STATUS_COMPLETED)
        {
            if (thiz->onSet != NULL)
            {
                thiz->onSet(o, thiz);
            }
            else
            {
                o->status = GB_MODEL_STATUS_INTERNAL_ERROR;
            }
        }
    }
    else
    {
        o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
    }
}

#if 0
static void GbProduct_TrySubscribe(GbProduct *thiz, GbPropertyOperation *o)
{
    GbService * service = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    service = GbProduct_GetService(thiz, o->pid.siid);
    if (service != NULL)
    {
        GbService_TrySubscribe(service, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_NOT_EXIST;
    }
}

static void GbProduct_TryUnsubscribe(GbProduct *thiz, GbPropertyOperation *o)
{
    GbService * service = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    service = GbProduct_GetService(thiz, o->pid.siid);
    if (service != NULL)
    {
        GbService_TryUnsubscribe(service, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_NOT_EXIST;
    }
}
#endif

static void GbProduct_TryInvoke(GbProduct *thiz, GbActionOperation *o)
{
    GbService * service = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);
    service = GbProduct_GetService(thiz, o->aid.siid);
    if (service != NULL)
    {
        GbService_TryInvoke(service, o);
        if (o->status == GB_MODEL_STATUS_COMPLETED)
        {
            if (thiz->onInvoke != NULL)
            {
                thiz->onInvoke(o, thiz);
                GbService_CheckResult(service, o);
            }
            else
            {
                o->status = GB_MODEL_STATUS_INTERNAL_ERROR;
            }
        }
    }
    else
    {
        o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
    }
}

GbPropertyOperations * GbProduct_GetAllProperties(GbProduct *thiz)
{
    GbPropertyOperations * operations = NULL;

    GB_RETURN_VAL_IF_FAIL(thiz, NULL);
    do
    {
        operations = GbPropertyOperations_New();
        if (operations == NULL)
        {
            GB_BASE_LOG_ERROR("GbPropertyOperations_New");
            break;
        }

        for (uint32_t i = 0; i < thiz->device.services.size; ++i)
        {
            GbService *service = (GbService *)GbList_GetAt(&thiz->device.services, i);
            for (uint32_t k = 0; k < service->properties.size; ++k)
            {
                GbProperty *property = (GbProperty *)GbList_GetAt(&service->properties, k);
                if (GbAccess_IsReadable(property->access))
                {
                    GbPropertyOperation * operation = GbPropertyOperation_NewFrom(thiz->config.did, service->iid, property->iid);
                    if (operation != NULL)
                    {
                        GbProduct_TryRead(thiz, operation);

                        if (GbList_AddTail(&operations->properties, operation) == NULL)
                        {
                            GB_BASE_LOG_ERROR("GbList_AddTail failed");
                        }
                    }
                    else
                    {
                        GB_BASE_LOG_ERROR("GbPropertyOperation_New");
                    }
                }
            }
        }

    } while (false);

    return operations;
}

void GbProduct_TryReadProperties(GbProduct *thiz, GbPropertyOperations *operations)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(operations);
    for (uint32_t i = 0; i < operations->properties.size; ++i)
    {
        GbPropertyOperation *o = (GbPropertyOperation *)GbList_GetAt(&operations->properties, i);
        if (GB_STR_EQUAL(thiz->config.did, o->pid.did))
        {
            GbProduct_TryRead(thiz, o);
        }
        else
        {
            o->status = GB_MODEL_STATUS_CHILD_NOT_FOUND;
        }
    }
}

void GbProduct_TryWriteProperties(GbProduct *thiz, GbPropertyOperations *operations)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(operations);
    for (uint32_t i = 0; i < operations->properties.size; ++i)
    {
        GbPropertyOperation *o = (GbPropertyOperation *)GbList_GetAt(&operations->properties, i);
        if (GB_STR_EQUAL(thiz->config.did, o->pid.did))
        {
            GbProduct_TryWrite(thiz, o);
        }
        else
        {
            o->status = GB_MODEL_STATUS_CHILD_NOT_FOUND;
        }
    }
}

#if 0
void GbProduct_TrySubscribeProperties(GbProduct *thiz, GbPropertyOperations *operations)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(operations);

    for (uint32_t i = 0; i < operations->operations.size; ++i)
    {
        GbPropertyOperation *o = (GbPropertyOperation *)GbList_GetAt(&operations->operations, i);
        if (GB_STR_EQUAL(thiz->config.did, o->pid.did))
        {
            GbProduct_TrySubscribe(thiz, o);
        }
        else
        {
            GbProduct_TrySubscribeChild(thiz, o);
        }
    }
}

void GbProduct_TryUnsubscribeProperties(GbProduct *thiz, GbPropertyOperations *operations)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(operations);

    for (uint32_t i = 0; i < operations->operations.size; ++i)
    {
        GbPropertyOperation *o = (GbPropertyOperation *)GbList_GetAt(&operations->operations, i);
        if (GB_STR_EQUAL(thiz->config.did, o->pid.did))
        {
            GbProduct_TryUnsubscribe(thiz, o);
        }
        else
        {
            GbProduct_TryUnsubscribeChild(thiz, o);
        }
    }
}
#endif

void GbProduct_TryInvokeAction(GbProduct *thiz, GbActionOperation *o)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);
    if (GB_STR_EQUAL(thiz->config.did, o->aid.did))
    {
        GbProduct_TryInvoke(thiz, o);
    }
    else
    {
        o->status = GB_MODEL_STATUS_CHILD_NOT_FOUND;
    }
}

void GbProduct_TryInvokeActions(GbProduct *thiz, GbActionOperations *operations)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(operations);
    for (uint32_t i = 0; i < operations->actions.size; ++i)
    {
        GbActionOperation *o = (GbActionOperation *)GbList_GetAt(&operations->actions, i);
        if (GB_STR_EQUAL(thiz->config.did, o->aid.did))
        {
            GbProduct_TryInvoke(thiz, o);
        }
        else
        {
            o->status = GB_MODEL_STATUS_CHILD_NOT_FOUND;
        }
    }
}

GbRet GbProduct_TryChangePropertyValue(GbProduct *thiz, GbPropertyOperation *o, bool save)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(o, GB_BASE_RET_E_NULL_PTR);
    do
    {
        GbService * service = GbProduct_GetService(thiz, o->pid.siid);
        if (service == NULL)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        GbService_TryChange(service, o, save);
    } while (false);

    return ret;
}

GbRet GbProduct_TryProduceEvent(GbProduct *thiz, GbEventOperation *o)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(o, GB_BASE_RET_E_NULL_PTR);
    do
    {
        GbService * service = GbProduct_GetService(thiz, o->eid.siid);
        if (service == NULL)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        GbService_TryProduce(service, o);
    } while (false);

    return ret;
}

GbRet GbProduct_DoChangePropertyValue(GbProduct *thiz, GbPropertyOperation *o)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(o, GB_BASE_RET_E_NULL_PTR);
    return GbProduct_TryChangePropertyValue(thiz, o, true);
}

GB_MODEL_API
GbPropertyOperations * GbProduct_GetChangedProperties(GbProduct *thiz)
{
    GbPropertyOperations *changed = NULL;

    GB_RETURN_VAL_IF_FAIL(thiz, NULL);
    changed = GbPropertyOperations_New();
    if (changed != NULL)
    {
        for (uint32_t i = 0; i < thiz->device.services.size; ++i)
        {
            GbService *s = (GbService *) GbList_GetAt(&thiz->device.services, i);
            for (uint32_t j = 0; j < s->properties.size; ++j)
            {
                GbProperty *p = (GbProperty *) GbList_GetAt(&s->properties, j);
                if (p->value != NULL)
                {
                    GbPropertyOperation *o = GbPropertyOperation_New();
                    if (o == NULL)
                    {
                        GB_BASE_LOG_ERROR("GbPropertyOperation_New failed!");
                        break;
                    }

                    strncpy(o->pid.did, thiz->config.did, GB_MODEL_DEVICE_ID_LENGTH);
                    o->pid.siid = s->iid;
                    o->pid.iid = p->iid;

                    o->value = GbJsonValue_NewFrom(p->value);
                    if (o->value == NULL)
                    {
                        GB_BASE_LOG_ERROR("GbJsonValue_NewFrom failed!");
                        GbPropertyOperation_Delete(o);
                        break;
                    }

                    if (GbList_AddTail(&changed->properties, o) == NULL)
                    {
                        GB_BASE_LOG_ERROR("GbList_AddTail failed!");
                        GbPropertyOperation_Delete(o);
                        break;
                    }
                }
            }
        }
    }

    return changed;
}
