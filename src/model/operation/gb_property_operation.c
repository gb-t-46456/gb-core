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
#include <gbcore/model/operation/gb_combination_value.h>
#include <gbcore/model/operation/gb_property_operation.h>

GbRet GbPropertyOperation_SetWireValue(GbPropertyOperation *thiz, const GbJsonValue *wire)
{
    GbJsonValue *decoded = NULL;
    GbJsonValue *newValue = NULL;
    bool compact = false;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(wire, GB_BASE_RET_E_NULL_PTR);

    decoded = GbCombinationValue_Decode(wire, &compact);
    if (decoded != NULL)
    {
        newValue = decoded;
    }
    else
    {
        newValue = GbJsonValue_NewFrom(wire);
        if (newValue == NULL)
        {
            return GB_BASE_RET_E_NO_MEMORY;
        }
        compact = false;
    }

    if (thiz->value != NULL)
    {
        GbJsonValue_Delete(thiz->value);
    }

    thiz->value = newValue;
    thiz->argumentsCompact = compact;

    return GB_BASE_RET_OK;
}

GbJsonValue * GbPropertyOperation_NewWireValue(const GbPropertyOperation *thiz)
{
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    if (thiz->value == NULL)
    {
        return NULL;
    }

    return GbCombinationValue_Encode(thiz->value, thiz->argumentsCompact);
}

GbRet GbPropertyOperation_Construct(GbPropertyOperation *thiz)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    memset(thiz, 0, sizeof(GbPropertyOperation));
    thiz->status = 0;

    return GB_BASE_RET_OK;
}

void GbPropertyOperation_Dispose(GbPropertyOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    if (thiz->value != NULL)
    {
        GbJsonValue_Delete(thiz->value);
        thiz->value = NULL;
    }
}

GbPropertyOperation * GbPropertyOperation_New(void)
{
    GbPropertyOperation *thiz = NULL;

    do
    {
        thiz = (GbPropertyOperation *)gb_malloc(sizeof(GbPropertyOperation));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbPropertyOperation_Construct(thiz)))
        {
            GbPropertyOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbPropertyOperation * GbPropertyOperation_NewFrom(const char *did, uint16_t siid, uint16_t piid)
{
    GbPropertyOperation *thiz = GbPropertyOperation_New();
    if (thiz != NULL)
    {
        strncpy(thiz->pid.did, did, GB_MODEL_DEVICE_ID_LENGTH);
        thiz->status = 0;
        thiz->pid.siid = siid;
        thiz->pid.iid = piid;
    }

    return thiz;
}

GbPropertyOperation * GbPropertyOperation_NewValue(const char *did, uint16_t siid, uint16_t piid, GbJsonValue *value)
{
    GbPropertyOperation *thiz = NULL;

    do
    {
        thiz = GbPropertyOperation_New();
        if (thiz == NULL)
        {
            break;
        }

        strncpy(thiz->pid.did, did, GB_MODEL_DEVICE_ID_LENGTH);
        thiz->status = 0;
        thiz->pid.siid = siid;
        thiz->pid.iid = piid;

        if (GB_RET_FAILED(GbPropertyOperation_SetWireValue(thiz, value)))
        {
            GbPropertyOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbPropertyOperation * GbPropertyOperation_CopyFrom(GbPropertyOperation *other)
{
    GbPropertyOperation * thiz = NULL;

    GB_RETURN_VAL_IF_FAIL(other, NULL);

    do
    {
        thiz = GbPropertyOperation_New();
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        GbRet ret = GbPropertyOperation_Copy(thiz, other);
        if (GB_RET_FAILED(ret))
        {
            GbPropertyOperation_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbRet GbPropertyOperation_Copy(GbPropertyOperation *thiz, GbPropertyOperation *other)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(other, GB_BASE_RET_E_NULL_PTR);

    do
    {
        if (thiz == other)
        {
            break;
        }

        strncpy(thiz->pid.did, other->pid.did, GB_MODEL_DEVICE_ID_LENGTH);
        thiz->pid.siid = other->pid.siid;
        thiz->pid.iid = other->pid.iid;
        thiz->status = other->status;
        thiz->argumentsCompact = other->argumentsCompact;
        strncpy(thiz->description, other->description, GB_MODEL_DESCRIPTION_LENGTH);

        if (thiz->value != NULL)
        {
            GbJsonValue_Delete(thiz->value);
            thiz->value = NULL;
        }

        if (other->value == NULL)
        {
            break;
        }

        thiz->value = GbJsonValue_NewFrom(other->value);
        if (thiz->value == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }
    } while (false);

    return ret;
}

void GbPropertyOperation_Delete(GbPropertyOperation *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbPropertyOperation_Dispose(thiz);
    gb_free(thiz);
}
