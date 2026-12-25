/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_STATUS_IOT_STATUS_H
#define GB_MODEL_IOT_TYPEDEF_STATUS_IOT_STATUS_H

#include <gbcore/model/device/gb_model_base.h>

/**
 * FOR GENERIC
 */
#define GB_MODEL_STATUS_COMPLETED                        (0)
#define GB_MODEL_STATUS_TO_BE_EXECUTE                    (1)
#define GB_MODEL_STATUS_INTERNAL_ERROR                   (-500)
#define GB_MODEL_STATUS_ACCESS_KEY_INVALID               (-501)
#define GB_MODEL_STATUS_DEVICE_ID_NOT_EXIST              (-502)
#define GB_MODEL_STATUS_QUERY_NOT_SUPPORTED              (-503)
#define GB_MODEL_STATUS_TIMEOUT                          (-504)

/**
 * FOR XCP DEVICE ENDPOINT VERIFY
 */
#define GB_MODEL_STATUS_DEVICE_ID_INVALID                (-100)
#define GB_MODEL_STATUS_DEVICE_TYPE_INVALID              (-101)
#define GB_MODEL_STATUS_PUBLIC_KEY_NOT_FOUND             (-102)
#define GB_MODEL_STATUS_SIGNATURE_NOT_FOUND              (-103)
#define GB_MODEL_STATUS_VERSION_NOT_FOUND                (-104)
#define GB_MODEL_STATUS_AUTHENTICATION_NOT_FOUND         (-105)
#define GB_MODEL_STATUS_AUTHENTICATION_NOT_SUPPORTED     (-106)
#define GB_MODEL_STATUS_STATUS_INVALID                   (-107)
#define GB_MODEL_STATUS_SIGNATURE_INVALID                (-108)
#define GB_MODEL_STATUS_CODEC_NOT_FOUND                  (-109)
#define GB_MODEL_STATUS_CODEC_NOT_IMPLEMENTED            (-110)
#define GB_MODEL_STATUS_DEVICE_ALREADY_ONLINE            (-111)

/**
 * FOR OPERATION
 */
#define GB_MODEL_STATUS_DEVICE_OFFLINE                   (-400)
#define GB_MODEL_STATUS_AUTHENTICATION_FAILED            (-401)
#define GB_MODEL_STATUS_CHILD_NOT_FOUND                  (-402)
#define GB_MODEL_STATUS_SERVICE_NOT_FOUND                (-410)

#define GB_MODEL_STATUS_PID_INVALID                      (-420)
#define GB_MODEL_STATUS_PROPERTY_NOT_FOUND               (-421)
#define GB_MODEL_STATUS_PROPERTY_CANNOT_READ             (-422)
#define GB_MODEL_STATUS_PROPERTY_CANNOT_WRITE            (-423)
#define GB_MODEL_STATUS_PROPERTY_CANNOT_NOTIFY           (-424)
#define GB_MODEL_STATUS_PROPERTY_VALUE_INVALID           (-425)
#define GB_MODEL_STATUS_PROPERTY_VALUE_ERROR             (-426)

#define GB_MODEL_STATUS_AID_INVALID                      (-430)
#define GB_MODEL_STATUS_ACTION_NOT_FOUND                 (-431)
#define GB_MODEL_STATUS_ACTION_IN_ERROR                  (-432)
#define GB_MODEL_STATUS_ACTION_IN_VALUE_INVALID          (-433)
#define GB_MODEL_STATUS_ACTION_OUT_ERROR                 (-434)
#define GB_MODEL_STATUS_ACTION_OUT_VALUE_INVALID         (-435)

#define GB_MODEL_STATUS_EID_INVALID                      (-440)
#define GB_MODEL_STATUS_EVENT_NOT_FOUND                  (-441)
#define GB_MODEL_STATUS_EVENT_ARGUMENTS_ERROR            (-442)
#define GB_MODEL_STATUS_EVENT_ARGUMENTS_VALUE_ERROR      (-443)

#endif /* GB_MODEL_IOT_TYPEDEF_STATUS_IOT_STATUS_H */
