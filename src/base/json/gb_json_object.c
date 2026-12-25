/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_boolean.h>
#include <gbcore/base/json/gb_json_decoder.h>
#include <gbcore/base/json/gb_json_encoder.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/portable/gb_alloc.h>

static void json_object_delete_value(void *value, void *context)
{
    GB_UNUSED(context);
    GbJsonValue_Delete((GbJsonValue *)value);
}

GbRet GbJsonObject_Construct(GbJsonObject *object)
{
    if (object == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    GbMap_Construct(&object->data);
    GbMap_SetDeleteListener(&object->data, json_object_delete_value, NULL);

    return GB_BASE_RET_OK;
}

void GbJsonObject_Dispose(GbJsonObject *object)
{
    if (object == NULL)
    {
        return;
    }

    GbMap_Dispose(&object->data);
}

GbJsonObject *GbJsonObject_New(void)
{
    GbJsonObject *object = (GbJsonObject *)gb_malloc(sizeof(GbJsonObject));

    if (object == NULL)
    {
        return NULL;
    }

    if (GbJsonObject_Construct(object) != GB_BASE_RET_OK)
    {
        gb_free(object);
        return NULL;
    }

    return object;
}

GbJsonObject *GbJsonObject_NewFrom(const GbJsonObject *other)
{
    GbJsonObject *object = NULL;
    const GbListNode *node = NULL;

    if (other == NULL)
    {
        return NULL;
    }

    object = GbJsonObject_New();
    if (object == NULL)
    {
        return NULL;
    }

    for (node = other->data.items.first; node != NULL; node = node->next)
    {
        const GbMapItem *item = (const GbMapItem *)node->data;
        GbJsonValue *copy = NULL;

        if (item == NULL)
        {
            continue;
        }

        copy = GbJsonValue_NewFrom((const GbJsonValue *)item->value);
        if (copy == NULL || GbJsonObject_PutValue(object, item->key, copy) != GB_BASE_RET_OK)
        {
            GbJsonValue_Delete(copy);
            GbJsonObject_Delete(object);
            return NULL;
        }
    }

    return object;
}

void GbJsonObject_Delete(GbJsonObject *object)
{
    if (object == NULL)
    {
        return;
    }

    GbJsonObject_Dispose(object);
    gb_free(object);
}

uint32_t GbJsonObject_GetSize(const GbJsonObject *object)
{
    return (object != NULL) ? GbMap_GetSize(&object->data) : 0U;
}

bool GbJsonObject_IsEmpty(const GbJsonObject *object)
{
    return (object == NULL) || GbMap_IsEmpty(&object->data);
}

bool GbJsonObject_ContainsKey(const GbJsonObject *object, const char *key)
{
    return (object != NULL) && GbMap_ContainsKey(&object->data, key);
}

GbJsonValue *GbJsonObject_GetValue(const GbJsonObject *object, const char *key)
{
    if (object == NULL)
    {
        return NULL;
    }

    return (GbJsonValue *)GbMap_GetValue(&object->data, key);
}

GbJsonObject *GbJsonObject_GetObject(const GbJsonObject *object, const char *key)
{
    GbJsonValue *value = GbJsonObject_GetValue(object, key);

    return (value != NULL && value->type == GB_JSON_OBJECT) ? value->data.object : NULL;
}

GbJsonNumber *GbJsonObject_GetNumber(const GbJsonObject *object, const char *key)
{
    GbJsonValue *value = GbJsonObject_GetValue(object, key);

    return (value != NULL && value->type == GB_JSON_NUMBER) ? value->data.number : NULL;
}

GbJsonArray *GbJsonObject_GetArray(const GbJsonObject *object, const char *key)
{
    GbJsonValue *value = GbJsonObject_GetValue(object, key);

    return (value != NULL && value->type == GB_JSON_ARRAY) ? value->data.array : NULL;
}

GbJsonString *GbJsonObject_GetString(const GbJsonObject *object, const char *key)
{
    GbJsonValue *value = GbJsonObject_GetValue(object, key);

    return (value != NULL && value->type == GB_JSON_STRING) ? value->data.string : NULL;
}

GbJsonBoolean *GbJsonObject_GetBoolean(const GbJsonObject *object, const char *key)
{
    GbJsonValue *value = GbJsonObject_GetValue(object, key);

    return (value != NULL && value->type == GB_JSON_BOOLEAN) ? value->data.boolean : NULL;
}

const char *GbJsonObject_GetStringValue(const GbJsonObject *object, const char *key)
{
    return GbJsonString_GetValue(GbJsonObject_GetString(object, key));
}

GbRet GbJsonObject_PutValue(GbJsonObject *object, const char *key, GbJsonValue *value)
{
    void *old_value = NULL;
    GbRet ret = GB_BASE_RET_OK;

    if (object == NULL || key == NULL || value == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    ret = GbMap_Put(&object->data, key, value, &old_value);
    if (ret != GB_BASE_RET_OK)
    {
        return ret;
    }

    if (old_value != NULL)
    {
        GbJsonValue_Delete((GbJsonValue *)old_value);
    }

    return GB_BASE_RET_OK;
}

static GbRet json_object_put_created(GbJsonObject *object,
                                           const char *key,
                                           GbJsonValue *value)
{
    GbRet ret = GB_BASE_RET_OK;

    if (value == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    ret = GbJsonObject_PutValue(object, key, value);
    if (ret != GB_BASE_RET_OK)
    {
        GbJsonValue_Delete(value);
    }

    return ret;
}

GbRet GbJsonObject_PutString(GbJsonObject *object, const char *key, const char *value)
{
    return json_object_put_created(object, key, GbJsonValue_NewString(value));
}

GbRet GbJsonObject_PutInteger(GbJsonObject *object, const char *key, int32_t value)
{
    return json_object_put_created(object, key, GbJsonValue_NewInteger(value));
}

GbRet GbJsonObject_PutFloat(GbJsonObject *object, const char *key, double value)
{
    return json_object_put_created(object, key, GbJsonValue_NewFloat(value));
}

GbRet GbJsonObject_PutBoolean(GbJsonObject *object, const char *key, bool value)
{
    return json_object_put_created(object, key, GbJsonValue_NewBoolean(value));
}

GbRet GbJsonObject_PutNull(GbJsonObject *object, const char *key)
{
    return json_object_put_created(object, key, GbJsonValue_NewNull());
}

GbRet GbJsonObject_PutNumber(GbJsonObject *object, const char *key, GbJsonNumber *value)
{
    return json_object_put_created(object, key, GbJsonValue_NewNumber(value));
}

GbRet GbJsonObject_PutObject(GbJsonObject *object, const char *key, GbJsonObject *value)
{
    return json_object_put_created(object, key, GbJsonValue_NewObject(value));
}

GbRet GbJsonObject_PutArray(GbJsonObject *object, const char *key, GbJsonArray *value)
{
    return json_object_put_created(object, key, GbJsonValue_NewArray(value));
}

GbRet GbJsonObject_AddValue(GbJsonObject *object, const char *key, const GbJsonValue *value)
{
    GbJsonValue *copy = GbJsonValue_NewFrom(value);

    return json_object_put_created(object, key, copy);
}

GbRet GbJsonObject_Remove(GbJsonObject *object, const char *key)
{
    if (object == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    return GbMap_Erase(&object->data, key);
}

GbRet GbJsonObject_Encode(const GbJsonObject *object, bool pretty, GbBuffer *buffer)
{
    return GbJsonEncoder_EncodeToBuffer(object, pretty, buffer);
}

char *GbJsonObject_ToString(const GbJsonObject *object, bool pretty)
{
    return GbJsonEncoder_ToString(object, pretty);
}

GbJsonObject *GbJsonObject_NewString(const char *string)
{
    GbJsonDecoder decoder;
    GbJsonObject *object = NULL;
    JsonDecoderStatus status = GB_JSON_DECODER_STATUS_OK;

    if (string == NULL)
    {
        return NULL;
    }

    if (GbJsonDecoder_Construct(&decoder) != GB_BASE_RET_OK)
    {
        return NULL;
    }

    object = GbJsonDecoder_Parse(&decoder, string, &status);
    GbJsonDecoder_Dispose(&decoder);

    return (status == GB_JSON_DECODER_STATUS_OK) ? object : NULL;
}

GbJsonObject *GbJsonObject_NewStringFast(const char *string)
{
    return GbJsonObject_NewString(string);
}

bool GbJsonObject_Equals(const GbJsonObject *object, const GbJsonObject *other)
{
    const GbListNode *node = NULL;

    if (object == other)
    {
        return true;
    }

    if (object == NULL || other == NULL)
    {
        return false;
    }

    if (GbJsonObject_GetSize(object) != GbJsonObject_GetSize(other))
    {
        return false;
    }

    for (node = object->data.items.first; node != NULL; node = node->next)
    {
        const GbMapItem *item = (const GbMapItem *)node->data;
        const GbJsonValue *other_value = NULL;

        if (item == NULL)
        {
            continue;
        }

        other_value = GbJsonObject_GetValue(other, item->key);
        if (other_value == NULL)
        {
            return false;
        }

        if (!GbJsonValue_Equals((const GbJsonValue *)item->value, other_value))
        {
            return false;
        }
    }

    return true;
}
