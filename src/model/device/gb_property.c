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
#include <gbcore/base/portable/gb_snprintf.h>
#include <gbcore/model/device/gb_status.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/model/device/gb_property.h>

static GbRet GbProperty_Construct(GbProperty *thiz, uint16_t iid);

static void GbProperty_Dispose(GbProperty *thiz);

GbProperty *GbProperty_New(uint16_t iid) {
    GbProperty *thiz = NULL;

    do {
        thiz = (GbProperty *) gb_malloc(sizeof(GbProperty));
        if (thiz == NULL) {
            GB_BASE_LOG_DEBUG("gb_malloc FAILED");
            break;
        }

        if (GB_RET_FAILED(GbProperty_Construct(thiz, iid))) {
            GbProperty_Delete(thiz);
            thiz = NULL;
            break;
        }
    } while (false);

    return thiz;
}

GbProperty *GbProperty_NewInstance(uint16_t iid,
                               const char *ns,
                               const char *name,
                               uint32_t uuid,
                               const char *vendor,
                               GbFormat format,
                               GbAccess access,
                               const char *unit
) {
    GbProperty *thiz = NULL;

    do {
        thiz = GbProperty_New(iid);
        if (thiz == NULL) {
            GB_BASE_LOG_DEBUG("GbProperty_New FAILED");
            break;
        }

        if (GB_RET_FAILED(GbUrn_Set(&thiz->type, ns, GB_MODEL_URN_PROPERTY, name, uuid, vendor))) {
            GbProperty_Delete(thiz);
            thiz = NULL;
            break;
        }

        thiz->format = format;
        thiz->access = access;
        thiz->unit = gb_strdup(unit);
    } while (false);

    return thiz;
}

static GbRet GbProperty_Construct(GbProperty *thiz, uint16_t iid)
{
    GbRet ret;

    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);

    do {
        memset(thiz, 0, sizeof(GbProperty));
        thiz->iid = iid;

        GbList_Construct(&thiz->members);

        ret = GbUrn_Construct(&thiz->type);
        if (GB_RET_FAILED(ret)) {
            GB_BASE_LOG_DEBUG("GbUrn_Construct FAILED: %s", GbRet_GetDescription( ret));
            break;
        }
    } while (false);

    return ret;
}

static void GbProperty_Dispose(GbProperty *thiz) {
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

    if (thiz->unit != NULL) {
        gb_free(thiz->unit);
        thiz->unit = NULL;
    }

    GbList_Dispose(&thiz->members);

    if (thiz->valueList != NULL) {
        GbValueList_Delete(thiz->valueList);
        thiz->valueList = NULL;
    }

    if (thiz->valueRange != NULL) {
        GbValueRange_Delete(thiz->valueRange);
        thiz->valueRange = NULL;
    }

    if (thiz->value != NULL) {
        GbJsonValue_Delete(thiz->value);
        thiz->value = NULL;
    }
}

void GbProperty_Delete(GbProperty *thiz) {
    GB_RETURN_IF_FAIL(thiz);

    GB_BASE_LOG_DEBUG("GbProperty_Delete (iid: %d)", thiz->iid);

    GbProperty_Dispose(thiz);
    gb_free(thiz);
}


static void GbProperty_set_string(char **dst, const char *value)
{
    if (*dst != NULL) {
        gb_free(*dst);
        *dst = NULL;
    }
    if (value != NULL && value[0] != '\0') {
        *dst = gb_strdup(value);
    }
}

void GbProperty_SetTypeUrn(GbProperty *thiz, const char *type_urn)
{
    GB_RETURN_IF_FAIL(thiz);
    GbProperty_set_string(&thiz->type_urn, type_urn);
}

void GbProperty_SetDescription(GbProperty *thiz, const char *description)
{
    GB_RETURN_IF_FAIL(thiz);
    GbProperty_set_string(&thiz->description, description);
}

void GbProperty_SetUnit(GbProperty *thiz, const char *unit) {
    GB_RETURN_IF_FAIL(thiz);

    if (thiz->unit != NULL) {
        gb_free(thiz->unit);
        thiz->unit = NULL;
    }

    if (unit != NULL && unit[0] != '\0') {
        thiz->unit = gb_strdup(unit);
    }
}

void GbProperty_SetScale(GbProperty *thiz, double scale) {
    GB_RETURN_IF_FAIL(thiz);

    thiz->scale = scale;
}

GbRet GbProperty_MemberAdd(GbProperty *thiz, GbProperty *member)
{
    GB_RETURN_VAL_IF_FAIL(thiz, GB_BASE_RET_E_NULL_PTR);
    GB_RETURN_VAL_IF_FAIL(member, GB_BASE_RET_E_NULL_PTR);

    if (GbList_AddTail(&thiz->members, member) == NULL) {
        GB_BASE_LOG_ERROR("GbProperty_MemberAdd FAILED");
        return GB_BASE_RET_E_OUT_OF_MEMORY;
    }

    return GB_BASE_RET_OK;
}

uint32_t GbProperty_GetMemberCount(GbProperty *thiz) {
    GB_RETURN_VAL_IF_FAIL(thiz, 0);

    return thiz->members.size;
}

GbProperty *GbProperty_GetMemberAt(GbProperty *thiz, uint32_t index) {
    GB_RETURN_VAL_IF_FAIL(thiz, NULL);

    return (GbProperty *) GbList_GetAt(&thiz->members, index);
}

static bool GbProperty_CheckValueType(GbProperty *thiz, GbJsonValue *value) {
    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(value, false);

    switch (thiz->format) {
        case GB_MODEL_FORMAT_BOOL:
            if (value->type == GB_JSON_BOOLEAN) {
                return true;
            }
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    if (value->data.number->value.intValue == 0 || value->data.number->value.intValue == 1) {
                        return true;
                    }
                }
            }
            return false;

        case GB_MODEL_FORMAT_STRING:
            return (value->type == GB_JSON_STRING);

        case GB_MODEL_FORMAT_FLOAT:
            if (value->type == GB_JSON_NUMBER) {
                return true;
            }
            return false;

        case GB_MODEL_FORMAT_UINT8:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_UINT8, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_UINT16:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_UINT16, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_UINT32:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_UINT32, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_INT8:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_INT8, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_INT16:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_INT16, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_INT:
        case GB_MODEL_FORMAT_INT32:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_INT32, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_INT64:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_INT64, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_TIMESTAMP:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_TIMESTAMP, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_BITMAP8:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_BITMAP8, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_BITMAP16:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_BITMAP16, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_BITMAP32:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_BITMAP32, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_BITMASK8:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_BITMASK8, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_BITMASK16:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_BITMASK16, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_SCALED16:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_SCALED16, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_SCALED32:
            if (value->type == GB_JSON_NUMBER) {
                if (value->data.number->type == GB_JSON_NUMBER_INTEGER) {
                    return GbFormat_CheckInteger(GB_MODEL_FORMAT_SCALED32, value->data.number->value.intValue);
                }
            }
            return false;

        case GB_MODEL_FORMAT_HEX:
            return (value->type == GB_JSON_STRING);

        case GB_MODEL_FORMAT_TLV8:
            return (value->type == GB_JSON_STRING);

        case GB_MODEL_FORMAT_COMBINATION:
            return (value->type == GB_JSON_OBJECT);

        default:
            return false;
    }
}

static bool GbProperty_CheckMembers(GbProperty *thiz, GbJsonValue *value) {
    GbJsonObject *object = NULL;
    uint32_t size = 0;
    uint32_t i = 0;

    GB_RETURN_VAL_IF_FAIL(thiz, false);
    GB_RETURN_VAL_IF_FAIL(value, false);

    object = value->data.object;
    if (object == NULL) {
        GB_BASE_LOG_ERROR("combination value is not an object");
        return false;
    }

    size = GbProperty_GetMemberCount(thiz);
    for (i = 0; i < size; ++i) {
        GbProperty *member = GbProperty_GetMemberAt(thiz, i);
        char key[16];
        GbJsonValue *memberValue = NULL;

        GB_RETURN_VAL_IF_FAIL(member, false);

        gb_snprintf(key, sizeof(key), "%u", member->iid);

        if (!GbJsonObject_ContainsKey(object, key)) {
            GB_BASE_LOG_ERROR("combination missing member, iid: %u", member->iid);
            return false;
        }

        memberValue = GbJsonObject_GetValue(object, key);
        if (memberValue == NULL) {
            GB_BASE_LOG_ERROR("combination member value is null, iid: %u", member->iid);
            return false;
        }

        if (!GbProperty_CheckValue(member, memberValue)) {
            GB_BASE_LOG_ERROR("combination member value invalid, iid: %u", member->iid);
            return false;
        }
    }

    return true;
}

bool GbProperty_CheckValue(GbProperty *thiz, GbJsonValue *value) {
    GB_RETURN_VAL_IF_FAIL(thiz, false);

    GB_BASE_LOG_DEBUG("GbProperty_CheckValue, iid: %d", thiz->iid);

    if (value == NULL) {
        GB_BASE_LOG_ERROR("value is null");
        return false;
    }

    if ((thiz->format == GB_MODEL_FORMAT_SCALED16 || thiz->format == GB_MODEL_FORMAT_SCALED32) && thiz->scale <= 0) {
        GB_BASE_LOG_ERROR("scale is required for format: %s", GbFormat_ToString(thiz->format));
        return false;
    }

    if (!GbProperty_CheckValueType(thiz, value)) {
        GB_BASE_LOG_ERROR("value type invalid: %s, property format: %s", GbJsonValueType_ToString(value->type),
                       GbFormat_ToString(thiz->format));
        return false;
    }

    if (thiz->format == GB_MODEL_FORMAT_COMBINATION) {
        return GbProperty_CheckMembers(thiz, value);
    }

    if (thiz->format == GB_MODEL_FORMAT_STRING && thiz->maxLength > 0) {
        if (GbJsonString_GetLength(value->data.string) > thiz->maxLength) {
            GB_BASE_LOG_ERROR("string too long, max-length: %u", thiz->maxLength);
            return false;
        }
    }

    if (thiz->valueRange != NULL) {
        return GbValueRange_CheckValue(thiz->valueRange, value);
    }

    if (thiz->valueList != NULL) {
        if (thiz->format == GB_MODEL_FORMAT_BITMAP8 || thiz->format == GB_MODEL_FORMAT_BITMAP16 || thiz->format == GB_MODEL_FORMAT_BITMAP32 ||
            thiz->format == GB_MODEL_FORMAT_BITMASK8 || thiz->format == GB_MODEL_FORMAT_BITMASK16) {
            return GbValueList_CheckBitmapValue(thiz->valueList, value);
        }
        return GbValueList_CheckValue(thiz->valueList, value);
    }

    return true;
}

void GbProperty_TryRead(GbProperty *thiz, GbPropertyOperation *o) {
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    GB_BASE_LOG_DEBUG("GbProperty_TryRead: %d", thiz->iid);

    if (!GbAccess_IsReadable(thiz->access)) {
        o->status = GB_MODEL_STATUS_PROPERTY_CANNOT_READ;
    }
}

void GbProperty_TryWrite(GbProperty *thiz, GbPropertyOperation *o) {
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    GB_BASE_LOG_DEBUG("GbProperty_TryWrite: %d", thiz->iid);

    do {
        if (!GbAccess_IsWritable(thiz->access)) {
            o->status = GB_MODEL_STATUS_PROPERTY_CANNOT_WRITE;
            break;
        }

        if (!GbProperty_CheckValue(thiz, o->value)) {
            o->status = GB_MODEL_STATUS_PROPERTY_VALUE_INVALID;
            break;
        }
    } while (false);
}

void GbProperty_TryChange(GbProperty *thiz, GbPropertyOperation *o, bool save) {
    GB_RETURN_IF_FAIL(thiz);
    GB_RETURN_IF_FAIL(o);

    GB_BASE_LOG_DEBUG("GbProperty_TryChange: %d", thiz->iid);

    do {
        if (!GbAccess_IsNotifiable(thiz->access)) {
            o->status = GB_MODEL_STATUS_PROPERTY_CANNOT_NOTIFY;
            break;
        }

        if (!GbProperty_CheckValue(thiz, o->value)) {
            o->status = GB_MODEL_STATUS_PROPERTY_VALUE_INVALID;
            break;
        }

        if (save) {
            if (thiz->value != NULL) {
                GbJsonValue_Delete(thiz->value);
                thiz->value = NULL;
            }

            thiz->value = GbJsonValue_NewFrom(o->value);
        }
    } while (false);
}

// void GbProperty_TrySubscribe(GbProperty *thiz, GbPropertyOperation *o) {
//     GB_RETURN_IF_FAIL(thiz);
//     GB_RETURN_IF_FAIL(o);
//
//     GB_BASE_LOG_DEBUG("GbProperty_TrySubscribe: %d", thiz->iid);
//
//     if (!GbAccess_IsNotifiable(thiz->access)) {
//         o->status = GB_MODEL_STATUS_PROPERTY_CANNOT_NOTIFY;
//     }
// }

// void GbProperty_TryUnsubscribe(GbProperty *thiz, GbPropertyOperation *o) {
//     GB_RETURN_IF_FAIL(thiz);
//     GB_RETURN_IF_FAIL(o);
//
//     GB_BASE_LOG_DEBUG("GbProperty_TryUnsubscribe: %d", thiz->iid);
//
//     if (!GbAccess_IsNotifiable(thiz->access)) {
//         o->status = GB_MODEL_STATUS_PROPERTY_CANNOT_NOTIFY;
//     }
// }
