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
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/model/device/gb_value_range.h>

static GbRet GbValueRange_Construct(GbValueRange *thiz, GbJsonValue *min, GbJsonValue *max, GbJsonValue *step)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(min, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(max, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(step, GB_BASE_RET_E_NULL_PTR);

    do
    {
        memset(thiz, 0, sizeof(GbValueRange));

        if (min->type != max->type || min->type != step->type)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        thiz->min = GbJsonValue_NewFrom(min);
        if (thiz->min == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        thiz->max = GbJsonValue_NewFrom(max);
        if (thiz->max == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        thiz->step = GbJsonValue_NewFrom(step);
        if (thiz->step == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }
    } while (false);

    return ret;
}

static GbRet GbValueRange_Construct2(GbValueRange *thiz, GbJsonArray *range)
{
    GbRet ret = GB_BASE_RET_OK;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(range, GB_BASE_RET_E_NULL_PTR);

    do
    {
        GbJsonValue *min = NULL;
        GbJsonValue *max = NULL;
        GbJsonValue *step = NULL;

        memset(thiz, 0, sizeof(GbValueRange));

        if (range->values.size != 3)
        {
            GB_BASE_LOG_ERROR("range.length invalid: %d", (int) (range->values.size));
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        min = (GbJsonValue *)GbList_GetAt(&range->values, 0);
        max = (GbJsonValue *)GbList_GetAt(&range->values, 1);
        step = (GbJsonValue *)GbList_GetAt(&range->values, 2);

        if (min->type != max->type || min->type != step->type)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        thiz->min = GbJsonValue_NewFrom(min);
        if (thiz->min == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        thiz->max = GbJsonValue_NewFrom(max);
        if (thiz->max == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }

        thiz->step = GbJsonValue_NewFrom(step);
        if (thiz->step == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }
    } while (false);

    return ret;
}

static void GbValueRange_Dispose(GbValueRange *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    if (thiz->min != NULL)
    {
        GbJsonValue_Delete(thiz->min);
        thiz->min = NULL;
    }

    if (thiz->max != NULL)
    {
        GbJsonValue_Delete(thiz->max);
        thiz->max = NULL;
    }

    if (thiz->step != NULL)
    {
        GbJsonValue_Delete(thiz->step);
        thiz->step = NULL;
    }
}

GbValueRange* GbValueRange_New(GbJsonValue *min, GbJsonValue *max, GbJsonValue *step)
{
    GbValueRange *thiz = NULL;

    GB_RETURN_VAL_IF_FAIL(min, NULL);
    GB_RETURN_VAL_IF_FAIL(max, NULL);
    GB_RETURN_VAL_IF_FAIL(step, NULL);

    do
    {
        thiz = (GbValueRange *) gb_malloc(sizeof(GbValueRange));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbValueRange_Construct(thiz, min, max, step)))
        {
            GbValueRange_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbValueRange *GbValueRange_NewFrom(GbJsonArray *range)
{
    GbValueRange *thiz = NULL;

    GB_RETURN_VAL_IF_FAIL(range, NULL);

    do
    {
        thiz = (GbValueRange *) gb_malloc(sizeof(GbValueRange));
        if (thiz == NULL)
        {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbValueRange_Construct2(thiz, range)))
        {
            GbValueRange_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

void GbValueRange_Delete(GbValueRange *thiz)
{
    GB_RETURN_IF_FAIL(thiz);

    GbValueRange_Dispose(thiz);
    gb_free(thiz);
}

static bool GbValueRange_CheckIntegerValue(GbValueRange *thiz, long value)
{
    long min = 0;
    long max = 0;
    long step = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, false);

    GB_BASE_LOG_DEBUG("GbValueRange_CheckIntegerValue: %ld", value);

    min = thiz->min->data.number->value.intValue;
    max = thiz->max->data.number->value.intValue;
    step = thiz->step->data.number->value.intValue;

    // fix step value
    if (step == 0)
    {
        step = 1;
    }

    for (long v = min; v <= max; v += step)
    {
        if (v == value)
        {
            return true;
        }
    }

    GB_BASE_LOG_ERROR("GbValueRange_CheckIntegerValue FAILED, invalid value: %ld", value);

    return false;
}

static bool GbValueRange_CheckFloatValue(GbValueRange *thiz, double value)
{
    double v = 0.0;
    double max = 0.0;
    double step = 0.0;

    GB_RETURN_VAL_IF_FAIL(thiz, false);

    GB_BASE_LOG_DEBUG("GbValueRange_CheckFloatValue: %f", value);

    v = thiz->min->data.number->value.floatValue;
    max = thiz->max->data.number->value.floatValue;
    step = thiz->step->data.number->value.floatValue;

    // fix step value
    if (step < 0.0001)
    {
        step = 0.0001;
    }

    while (v < max)
    {
        double difference = (v - value);
        if (difference > -0.0001 && difference < 0.0001)
        {
            return true;
        }

        v += step;
    }

    GB_BASE_LOG_ERROR("GbValueRange_CheckFloatValue FAILED, invalid value: %f", value);

    return false;
}

static bool GbValueRange_CheckHexValue(GbValueRange *thiz, GbJsonString *hex)
{
    char *stop = NULL;
    uint32_t min = 0;
    uint32_t max = 0;
    uint32_t step = 0;
    uint32_t value = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(hex, false);

    GB_BASE_LOG_DEBUG("GbValueRange_CheckHexValue: %s", hex->value);

    if (thiz->min == NULL || thiz->max == NULL || thiz->step == NULL)
    {
        GB_BASE_LOG_ERROR("check hex value error: min/max/step is null");
        return false;
    }

    if (thiz->min->type != GB_JSON_STRING)
    {
        GB_BASE_LOG_ERROR("check hex value error: GbValueRange not hex");
        return false;
    }

    if (thiz->min->data.string->value == NULL || thiz->max->data.string->value == NULL || thiz->step->data.string->value == NULL)
    {
        GB_BASE_LOG_ERROR("check hex value error: min/max/step.string is null");
        return false;
    }

    min = (uint32_t) strtol(thiz->min->data.string->value, &stop, 16);
    max = (uint32_t) strtol(thiz->max->data.string->value, &stop, 16);
    step = (uint32_t) strtol(thiz->step->data.string->value, &stop, 16);
    value = (uint32_t) strtol(hex->value, &stop, 16);

    GB_BASE_LOG_DEBUG("check hex value: (%d, %d, %d), value = %d", (int) min, (int) max, (int) step, (int) value);

    for (uint32_t v = min; v <= max; v += step)
    {
        if (value == v)
        {
            return true;
        }
    }

    GB_BASE_LOG_ERROR("GbValueRange_CheckHexValue FAILED, invalid value: %s", hex->value);

    return false;
}

static bool GbValueRange_CheckNumberValue(GbValueRange *thiz, GbJsonNumber *number)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(number, false);

    if (thiz->min == NULL || thiz->max == NULL || thiz->step == NULL)
    {
        GB_BASE_LOG_ERROR("check number value error, min/max/step is null");
        return false;
    }

    if (thiz->min->type != GB_JSON_NUMBER)
    {
        GB_BASE_LOG_ERROR("check number value error, min/max/step.type is not GbJsonNumber");
        return false;
    }

    // thiz.integer : value.float
    if (thiz->min->data.number->type == GB_JSON_NUMBER_INTEGER && number->type == GB_JSON_NUMBER_FLOAT)
    {
        GB_BASE_LOG_ERROR("check number value error, value type invalid: %d", number->type);
        return false;
    }

    // thiz.integer: value.integer
    if (thiz->min->data.number->type == GB_JSON_NUMBER_INTEGER)
    {
        return GbValueRange_CheckIntegerValue(thiz, number->value.intValue);
    }

    // thiz.float: value.integer
    if (number->type == GB_JSON_NUMBER_INTEGER)
    {
        return GbValueRange_CheckFloatValue(thiz, (double) number->value.intValue);
    }

    // thiz.float: value.float
    return GbValueRange_CheckFloatValue(thiz, number->value.floatValue);
}

bool GbValueRange_CheckValue(GbValueRange *thiz, GbJsonValue *value)
{
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(value, false);

    GB_BASE_LOG_DEBUG("GbValueRange_CheckValue");

    switch (value->type)
    {
        case GB_JSON_STRING:
            return GbValueRange_CheckHexValue(thiz, value->data.string);

        case GB_JSON_NUMBER:
            return GbValueRange_CheckNumberValue(thiz, value->data.number);

        default:
            GB_BASE_LOG_ERROR("GbValueRange_CheckValue FAILED, value type error: %d", value->type);
            return false;
    }
}
