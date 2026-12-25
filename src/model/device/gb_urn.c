/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/string/gb_str_split.h>
#include <gbcore/base/string/gb_string_array.h>
#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/device/gb_urn.h>

GbRet GbUrn_Construct(GbUrn *thiz)
{
    memset(thiz, 0, sizeof(GbUrn));

    return GB_BASE_RET_OK;
}

void GbUrn_Dispose(GbUrn *thiz)
{
    if (thiz->ns != NULL)
    {
        gb_free(thiz->ns);
    }

    if (thiz->name != NULL)
    {
        gb_free(thiz->name);
    }

    if (thiz->vendor != NULL)
    {
        gb_free(thiz->vendor);
    }

    memset(thiz, 0, sizeof(GbUrn));
}

GbRet GbUrn_Set(GbUrn *thiz, const char *ns, GbUrnType type, const char *name, uint32_t value, const char *vendor)
{
    GbRet ret = GB_BASE_RET_OK;

    do
    {
        size_t length = 0;

        /**
         * ns
         */
        if (thiz->ns != NULL)
        {
            gb_free(thiz->ns);
        }
        length = strlen(ns) + 1;
        thiz->ns = gb_malloc(length);
        if (thiz->ns == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }
        memset(thiz->ns, 0, length);
        strncpy(thiz->ns, ns, length);

        /**
         * name
         */
        if (thiz->name != NULL)
        {
            gb_free(thiz->name);
        }
        length = strlen(name) + 1;
        thiz->name = gb_malloc(length);
        if (thiz->name == NULL)
        {
            ret = GB_BASE_RET_E_NO_MEMORY;
            break;
        }
        memset(thiz->name, 0, length);
        strncpy(thiz->name, name, length);

        /**
         * type
         */
        thiz->type = type;

        /**
         * value
         */
        thiz->value = value;

        /**
         * vendor
         */
        if (thiz->vendor != NULL)
        {
            gb_free(thiz->vendor);
            thiz->vendor = NULL;
        }
        if (vendor != NULL)
        {
            length = strlen(vendor) + 1;
            thiz->vendor = gb_malloc(length);
            if (thiz->vendor == NULL)
            {
                ret = GB_BASE_RET_E_NO_MEMORY;
                break;
            }
            memset(thiz->vendor, 0, length);
            strncpy(thiz->vendor, vendor, length);
        }
    } while (false);

    return ret;
}

GbRet GbUrn_SetString(GbUrn *thiz, const char *string)
{
    GbRet ret = GB_BASE_RET_OK;
    GbStringArray *array = NULL;

    do
    {
        const char *urn = NULL;
        const char *ns = NULL;
        const char *type = NULL;
        const char *name = NULL;
        const char *value = NULL;
        const char *vendor = NULL;
        uint32_t v = 0;
        char *p = NULL;

        array = GbStringArray_NewString(string, ":");
        if (array == NULL)
        {
            GB_BASE_LOG_ERROR("GbStringArray_NewString FAILED");
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        if (! (array->values.size == 5 || array->values.size == 6))
        {
            GB_BASE_LOG_ERROR("array.values.size INVALID: %d", (int) (array->values.size));
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        urn = (const char *) GbList_GetAt(&array->values, 0);
        if (! GB_STR_EQUAL(urn, "urn"))
        {
            GB_BASE_LOG_ERROR("urn FAILED: %s", urn);
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        ns = (const char *) GbList_GetAt(&array->values, 1);
        type = (const char *) GbList_GetAt(&array->values, 2);
        name = (const char *) GbList_GetAt(&array->values, 3);
        value = (const char *) GbList_GetAt(&array->values, 4);
        vendor = (const char *) GbList_GetAt(&array->values, 5);

        v = (uint32_t) strtol(value, &p, 16);

        ret = GbUrn_Set(thiz, ns, GbUrnType_Retrieve(type), name, v, vendor);
        if (GB_RET_FAILED(ret))
        {
            GB_BASE_LOG_ERROR("GbUrn_Set FAILED");
            break;
        }
    } while (false);

    if (array != NULL)
    {
        GbStringArray_Delete(array);
    }

    return ret;
}
