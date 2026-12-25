/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_MODEL_IOT_TYPEDEF_PRODUCT_CONFIG_PRODUCT_CONFIG_H
#define GB_MODEL_IOT_TYPEDEF_PRODUCT_CONFIG_PRODUCT_CONFIG_H

#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/device/gb_model_constant.h>

GB_BEGIN_DECLS

typedef struct
{
    char                        did[GB_MODEL_DEVICE_ID_LENGTH + 1];
    char                        serialNumber[GB_MODEL_SERIAL_NUMBER_LENGTH + 1];
    char                        type[GB_MODEL_DEVICE_TYPE_LENGTH + 1];
    uint16_t                    productId;
    uint16_t                    productVersion;
} GbProductConfig;

GB_END_DECLS

#endif /* GB_MODEL_IOT_TYPEDEF_PRODUCT_CONFIG_PRODUCT_CONFIG_H */
