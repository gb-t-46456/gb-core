/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_DEVICE_URN_URN_H
#define GB_MODEL_IOT_TYPEDEF_DEVICE_URN_URN_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_urn_type.h>

GB_BEGIN_DECLS

/**
 * <URN> ::= "urn:"<namespace>":"<type>":"<name>":"<value>[":"<organization>":"<model>":"<version>]
 *
 * urn:homekit-spec:device:light:00000001
 * urn:homekit-spec:service:switch:00000014
 * urn:homekit-spec:property:on:00000030
 *
 * urn:homekit-spec:device:light:00000001:a:b:1
 * urn:homekit-spec:device:light:00000001:x:y:1
 *
 */

typedef struct
{
    char        * ns;
    GbUrnType       type;
    char        * name;
    uint32_t      value;
    char        * vendor;
} GbUrn;

GB_MODEL_API
GbRet GbUrn_Construct(GbUrn *thiz);

GB_MODEL_API
void GbUrn_Dispose(GbUrn *thiz);

GB_MODEL_API
GbRet GbUrn_Set(GbUrn *thiz, const char *ns, GbUrnType type, const char *name, uint32_t value, const char *vendor);

GB_MODEL_API
GbRet GbUrn_SetString(GbUrn *thiz, const char *string);

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_DEVICE_URN_URN_H */
