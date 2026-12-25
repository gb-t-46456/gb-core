/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>
#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/operation/gb_action_operation.h>
#include <gbcore/model/operation/gb_event_operation.h>
#include <gbcore/model/operation/gb_property_operation.h>
#include <gbcore/model/product/gb_product_operator.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

static GbRet GbProduct_Construct(GbProduct *thiz);
static void GbProduct_Dispose(GbProduct *thiz);

static void set_string(char **dst, const char *value)
{
    if (*dst != NULL)
    {
        gb_free(*dst);
        *dst = NULL;
    }
    if (value != NULL && value[0] != '\0')
    {
        *dst = gb_strdup(value);
    }
}

GbProduct *GbProduct_New(void)
{
    GbProduct *thiz = NULL;

    do
    {
        thiz = (GbProduct *)gb_malloc(sizeof(GbProduct));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbProduct_Construct(thiz)))
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

static GbRet GbProduct_Construct(GbProduct *thiz)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    memset(thiz, 0, sizeof(GbProduct));
    ret = GbDevice_Construct(&thiz->device);
    if (GB_RET_FAILED(ret))
    {
        GB_BASE_LOG_DEBUG("GbDevice_Construct FAILED: %s", GbRet_GetDescription(ret));
    }
    return ret;
}

static void GbProduct_Dispose(GbProduct *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbDevice_Dispose(&thiz->device);
    if (thiz->type_urn != NULL) gb_free(thiz->type_urn);
    if (thiz->description != NULL) gb_free(thiz->description);
    thiz->type_urn = NULL;
    thiz->description = NULL;
}

void GbProduct_Delete(GbProduct *thiz)
{
    GB_RETURN_IF_FAIL(thiz);
    GbProduct_Dispose(thiz);
    gb_free(thiz);
}

void GbProduct_SetTypeUrn(GbProduct *thiz, const char *type_urn)
{
    GB_RETURN_IF_FAIL(thiz);
    set_string(&thiz->type_urn, type_urn);
}

void GbProduct_SetDescription(GbProduct *thiz, const char *description)
{
    GB_RETURN_IF_FAIL(thiz);
    set_string(&thiz->description, description);
}

bool GbProduct_CheckHandler(GbProduct *thiz)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);

    if (thiz->onSet == NULL)
    {
        GB_BASE_LOG_ERROR("GbProperty Setter is null");
        return false;
    }
    if (thiz->onGet == NULL)
    {
        GB_BASE_LOG_ERROR("GbProperty Getter is null");
        return false;
    }
    if (thiz->onInvoke == NULL)
    {
        GB_BASE_LOG_ERROR("GbAction Invocation is null");
    }
    return true;
}

void GbProduct_GetNextStanzaId(GbProduct *thiz, char *buf, size_t size)
{
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(buf);
    if (size == 0) return;
    snprintf(buf, size, "%u", ++thiz->stanzaId);
}

static bool product_send(GbProduct *thiz, GbJsonObject *root)
{
    if (thiz->send == NULL)
    {
        GbJsonObject_Delete(root);
        return false;
    }
    GbRet ret = thiz->send(root, thiz, thiz->sendCtx);
    GbJsonObject_Delete(root);
    return GB_RET_SUCCEEDED(ret);
}

static bool build_properties_changed(GbProduct *thiz, const GbPropertyOperation *op,
                                     GbJsonObject **out)
{
    GbJsonObject *root = GbJsonObject_New();
    GbJsonObject *iq = GbJsonObject_New();
    GbJsonObject *content = GbJsonObject_New();
    GbJsonArray *properties = GbJsonArray_New();
    GbJsonObject *item = GbJsonObject_New();
    char id[32];
    char pid[GB_MODEL_DEVICE_ID_LENGTH + 32];

    if (!root || !iq || !content || !properties || !item) goto fail;
    GbProduct_GetNextStanzaId(thiz, id, sizeof(id));
    snprintf(pid, sizeof(pid), "%s.%u.%u", thiz->config.did,
             (unsigned)op->pid.siid, (unsigned)op->pid.iid);

    if (GB_RET_FAILED(GbJsonObject_PutString(item, "pid", pid))) goto fail;
    GbJsonValue *copy = GbJsonValue_NewFrom(op->value);
    if (!copy || GB_RET_FAILED(GbJsonObject_PutValue(item, "value", copy)))
    {
        if (copy) GbJsonValue_Delete(copy);
        goto fail;
    }
    if (GB_RET_FAILED(GbJsonArray_AddObject(properties, item))) goto fail;
    item = NULL;
    if (GB_RET_FAILED(GbJsonObject_PutArray(content, "properties", properties))) goto fail;
    properties = NULL;
    if (GB_RET_FAILED(GbJsonObject_PutString(iq, "id", id)) ||
        GB_RET_FAILED(GbJsonObject_PutString(iq, "method", "urn:xiot:properties-changed")) ||
        GB_RET_FAILED(GbJsonObject_PutObject(iq, "content", content)))
        goto fail;
    content = NULL;
    if (GB_RET_FAILED(GbJsonObject_PutObject(root, "iq", iq))) goto fail;
    iq = NULL;
    *out = root;
    return true;

fail:
    if (item) GbJsonObject_Delete(item);
    if (properties) GbJsonArray_Delete(properties);
    if (content) GbJsonObject_Delete(content);
    if (iq) GbJsonObject_Delete(iq);
    if (root) GbJsonObject_Delete(root);
    return false;
}

void GbProduct_ChangePropertyValue(GbProduct *thiz, int siid, int piid, GbJsonValue *value)
{
    GbPropertyOperation *op = NULL;

    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(value);

    op = GbPropertyOperation_NewValue(thiz->config.did, (uint16_t)siid, (uint16_t)piid, value);
    if (op == NULL) return;

    GbRet ret = GbProduct_TryChangePropertyValue(thiz, op, false);
    if (GB_RET_SUCCEEDED(ret) && op->status == GB_MODEL_STATUS_COMPLETED && op->value != NULL)
    {
        GbJsonObject *root = NULL;
        if (build_properties_changed(thiz, op, &root))
        {
            (void)product_send(thiz, root);
        }
        else
        {
            GB_BASE_LOG_WARN("skip properties-changed: encode failed");
        }
    }
    else
    {
        GB_BASE_LOG_WARN("skip properties-changed (ret=%d, status=%d)", ret, op->status);
    }
    GbPropertyOperation_Delete(op);
}

static bool GbProduct_CheckEventArguments(GbProduct *thiz, uint16_t siid, uint16_t eiid,
                                          const GbJsonArray *arguments)
{
    GbEventOperation operation;
    GbJsonValue *wire = NULL;
    bool valid = false;

    if (GB_RET_FAILED(GbEventOperation_Construct(&operation))) return false;

    do
    {
        GbJsonArray *copy = NULL;

        snprintf(operation.eid.did, sizeof(operation.eid.did), "%s", thiz->config.did);
        operation.eid.siid = siid;
        operation.eid.iid = eiid;

        if (arguments != NULL && GbJsonArray_GetSize(arguments) > 0)
        {
            copy = GbJsonArray_NewFrom(arguments);
            if (copy == NULL) break;
            wire = GbJsonValue_NewArray(copy);
            if (wire == NULL) break;
            if (GB_RET_FAILED(GbArgumentOperations_Decode(wire, &operation.arguments,
                                                          &operation.argumentsCompact)))
                break;
        }

        if (GB_RET_FAILED(GbProduct_TryProduceEvent(thiz, &operation))) break;
        valid = (operation.status == 0);
    } while (false);

    if (wire != NULL) GbJsonValue_Delete(wire);
    GbEventOperation_Dispose(&operation);
    return valid;
}

void GbProduct_NotifyEventOccurred(GbProduct *thiz, int siid, int eiid, GbJsonArray *arguments)
{
    GbJsonObject *root = NULL;
    GbJsonObject *message = NULL;
    GbJsonObject *payload = NULL;
    GbJsonArray *copy = NULL;
    char id[32];
    char eid[GB_MODEL_DEVICE_ID_LENGTH + 32];

    GB_RETURN_IF_FAIL(thiz);

    if (!GbProduct_CheckEventArguments(thiz, (uint16_t)siid, (uint16_t)eiid, arguments))
    {
        GB_BASE_LOG_WARN("GbProduct_NotifyEventOccurred: argument check failed (siid=%d eiid=%d)",
                         siid, eiid);
        return;
    }

    root = GbJsonObject_New();
    message = GbJsonObject_New();
    payload = GbJsonObject_New();
    if (arguments != NULL) copy = GbJsonArray_NewFrom(arguments);
    else copy = GbJsonArray_New();
    if (!root || !message || !payload || !copy) goto fail;

    GbProduct_GetNextStanzaId(thiz, id, sizeof(id));
    snprintf(eid, sizeof(eid), "%s.%u.%u", thiz->config.did,
             (unsigned)siid, (unsigned)eiid);
    if (GB_RET_FAILED(GbJsonObject_PutString(payload, "eid", eid)))
        goto fail;
    if (GB_RET_FAILED(GbJsonObject_PutArray(payload, "arguments", copy)))
        goto fail;
    copy = NULL;
    if (GB_RET_FAILED(GbJsonObject_PutString(message, "id", id)) ||
        GB_RET_FAILED(GbJsonObject_PutString(message, "topic", "urn:xiot:device")) ||
        GB_RET_FAILED(GbJsonObject_PutString(message, "type", "event-occurred")) ||
        GB_RET_FAILED(GbJsonObject_PutObject(message, "payload", payload)))
        goto fail;
    payload = NULL;
    if (GB_RET_FAILED(GbJsonObject_PutObject(root, "message", message)))
        goto fail;
    message = NULL;
    (void)product_send(thiz, root);
    return;

fail:
    if (copy) GbJsonArray_Delete(copy);
    if (payload) GbJsonObject_Delete(payload);
    if (message) GbJsonObject_Delete(message);
    if (root) GbJsonObject_Delete(root);
}
