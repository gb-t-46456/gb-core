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
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/portable/gb_alloc.h>

static GbJsonValue *json_value_alloc(GbJsonValueType type)
{
    GbJsonValue *value = (GbJsonValue *)gb_malloc(sizeof(GbJsonValue));

    if (value == NULL)
    {
        return NULL;
    }

    value->type = type;
    memset(&value->data, 0, sizeof(value->data));

    return value;
}

GbJsonValue *GbJsonValue_New(void)
{
    return json_value_alloc(GB_JSON_UNDEFINED);
}

GbJsonValue *GbJsonValue_NewStringLength(const char *string, size_t length)
{
    GbJsonValue *value = json_value_alloc(GB_JSON_STRING);
    GbJsonString *data = NULL;

    if (value == NULL)
    {
        return NULL;
    }

    data = GbJsonString_NewLength(string, length);
    if (data == NULL)
    {
        gb_free(value);
        return NULL;
    }

    value->data.string = data;
    return value;
}

GbJsonValue *GbJsonValue_NewString(const char *string)
{
    if (string == NULL)
    {
        return NULL;
    }

    return GbJsonValue_NewStringLength(string, strlen(string));
}

GbJsonValue *GbJsonValue_NewNumber(GbJsonNumber *number)
{
    GbJsonValue *value = NULL;

    if (number == NULL)
    {
        return NULL;
    }

    value = json_value_alloc(GB_JSON_NUMBER);
    if (value == NULL)
    {
        GbJsonNumber_Delete(number);
        return NULL;
    }

    value->data.number = number;
    return value;
}

GbJsonValue *GbJsonValue_NewInteger(int32_t integer)
{
    return GbJsonValue_NewNumber(GbJsonNumber_NewInteger(integer));
}

GbJsonValue *GbJsonValue_NewFloat(double real)
{
    return GbJsonValue_NewNumber(GbJsonNumber_NewFloat(real));
}

GbJsonValue *GbJsonValue_NewBoolean(bool boolean)
{
    GbJsonValue *value = json_value_alloc(GB_JSON_BOOLEAN);
    GbJsonBoolean *data = NULL;

    if (value == NULL)
    {
        return NULL;
    }

    data = GbJsonBoolean_New(boolean);
    if (data == NULL)
    {
        gb_free(value);
        return NULL;
    }

    value->data.boolean = data;
    return value;
}

GbJsonValue *GbJsonValue_NewNull(void)
{
    return json_value_alloc(GB_JSON_NULL);
}

GbJsonValue *GbJsonValue_NewObject(GbJsonObject *object)
{
    GbJsonValue *value = NULL;

    if (object == NULL)
    {
        return NULL;
    }

    value = json_value_alloc(GB_JSON_OBJECT);
    if (value == NULL)
    {
        GbJsonObject_Delete(object);
        return NULL;
    }

    value->data.object = object;
    return value;
}

GbJsonValue *GbJsonValue_NewArray(GbJsonArray *array)
{
    GbJsonValue *value = NULL;

    if (array == NULL)
    {
        return NULL;
    }

    value = json_value_alloc(GB_JSON_ARRAY);
    if (value == NULL)
    {
        GbJsonArray_Delete(array);
        return NULL;
    }

    value->data.array = array;
    return value;
}

GbJsonValue *GbJsonValue_NewValue(GbJsonValueType type, void *data)
{
    GbJsonValue *value = NULL;

    switch (type)
    {
        case GB_JSON_UNDEFINED:
            return GbJsonValue_New();

        case GB_JSON_NULL:
            return GbJsonValue_NewNull();

        case GB_JSON_STRING:
            if (data == NULL)
            {
                return NULL;
            }
            value = json_value_alloc(GB_JSON_STRING);
            if (value != NULL)
            {
                value->data.string = (GbJsonString *)data;
            }
            return value;

        case GB_JSON_NUMBER:
            if (data == NULL)
            {
                return NULL;
            }
            value = json_value_alloc(GB_JSON_NUMBER);
            if (value != NULL)
            {
                value->data.number = (GbJsonNumber *)data;
            }
            return value;

        case GB_JSON_OBJECT:
            if (data == NULL)
            {
                return NULL;
            }
            value = json_value_alloc(GB_JSON_OBJECT);
            if (value != NULL)
            {
                value->data.object = (GbJsonObject *)data;
            }
            return value;

        case GB_JSON_ARRAY:
            if (data == NULL)
            {
                return NULL;
            }
            value = json_value_alloc(GB_JSON_ARRAY);
            if (value != NULL)
            {
                value->data.array = (GbJsonArray *)data;
            }
            return value;

        case GB_JSON_BOOLEAN:
            if (data == NULL)
            {
                return NULL;
            }
            value = json_value_alloc(GB_JSON_BOOLEAN);
            if (value != NULL)
            {
                value->data.boolean = (GbJsonBoolean *)data;
            }
            return value;

        default:
            return NULL;
    }
}

GbJsonValue *GbJsonValue_NewFrom(const GbJsonValue *other)
{
    if (other == NULL)
    {
        return NULL;
    }

    switch (other->type)
    {
        case GB_JSON_UNDEFINED:
            return GbJsonValue_New();

        case GB_JSON_NULL:
            return GbJsonValue_NewNull();

        case GB_JSON_STRING:
            if (other->data.string == NULL)
            {
                return NULL;
            }
            return GbJsonValue_NewStringLength(other->data.string->value,
                                             other->data.string->length);

        case GB_JSON_NUMBER:
            if (other->data.number == NULL)
            {
                return NULL;
            }
            if (other->data.number->type == GB_JSON_NUMBER_INTEGER)
            {
                return GbJsonValue_NewInteger(other->data.number->value.intValue);
            }
            return GbJsonValue_NewFloat(other->data.number->value.floatValue);

        case GB_JSON_OBJECT:
            if (other->data.object == NULL)
            {
                return NULL;
            }
            return GbJsonValue_NewObject(GbJsonObject_NewFrom(other->data.object));

        case GB_JSON_ARRAY:
            if (other->data.array == NULL)
            {
                return NULL;
            }
            return GbJsonValue_NewArray(GbJsonArray_NewFrom(other->data.array));

        case GB_JSON_BOOLEAN:
            if (other->data.boolean == NULL)
            {
                return NULL;
            }
            return GbJsonValue_NewBoolean(other->data.boolean->value);

        default:
            return NULL;
    }
}

void GbJsonValue_Delete(GbJsonValue *value)
{
    if (value == NULL)
    {
        return;
    }

    switch (value->type)
    {
        case GB_JSON_STRING:
            GbJsonString_Delete(value->data.string);
            break;

        case GB_JSON_NUMBER:
            GbJsonNumber_Delete(value->data.number);
            break;

        case GB_JSON_OBJECT:
            GbJsonObject_Delete(value->data.object);
            break;

        case GB_JSON_ARRAY:
            GbJsonArray_Delete(value->data.array);
            break;

        case GB_JSON_BOOLEAN:
            GbJsonBoolean_Delete(value->data.boolean);
            break;

        case GB_JSON_UNDEFINED:
        case GB_JSON_NULL:
        default:
            break;
    }

    value->type = GB_JSON_UNDEFINED;
    memset(&value->data, 0, sizeof(value->data));
    gb_free(value);
}

bool GbJsonValue_Equals(const GbJsonValue *value, const GbJsonValue *other)
{
    if (value == other)
    {
        return true;
    }

    if (value == NULL || other == NULL)
    {
        return false;
    }

    if (value->type != other->type)
    {
        return false;
    }

    switch (value->type)
    {
        case GB_JSON_STRING:
            return GbJsonString_Equals(value->data.string, other->data.string);

        case GB_JSON_NUMBER:
            return GbJsonNumber_Equals(value->data.number, other->data.number);

        case GB_JSON_OBJECT:
            return GbJsonObject_Equals(value->data.object, other->data.object);

        case GB_JSON_ARRAY:
            return GbJsonArray_Equals(value->data.array, other->data.array);

        case GB_JSON_BOOLEAN:
            return GbJsonBoolean_Equals(value->data.boolean, other->data.boolean);

        case GB_JSON_UNDEFINED:
        case GB_JSON_NULL:
            return true;

        default:
            return false;
    }
}
