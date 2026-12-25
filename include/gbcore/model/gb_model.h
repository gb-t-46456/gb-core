/*
 * gb-core model - umbrella header for the generated-device model framework.
 *
 * The model is built from GbProduct / GbService / GbProperty / GbAction /
 * GbEvent objects (typically emitted by gb-device-generator).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GBCORE_MODEL_GB_MODEL_H
#define GBCORE_MODEL_GB_MODEL_H

#include <gbcore/model/device/gb_access.h>
#include <gbcore/model/device/gb_action.h>
#include <gbcore/model/device/gb_action_handler.h>
#include <gbcore/model/operation/gb_action_operation.h>
#include <gbcore/model/operation/gb_action_operations.h>
#include <gbcore/model/device/gb_argument.h>
#include <gbcore/model/operation/gb_argument_operation.h>
#include <gbcore/model/device/gb_device.h>
#include <gbcore/model/device/gb_event.h>
#include <gbcore/model/operation/gb_event_operation.h>
#include <gbcore/model/device/gb_event_observer.h>
#include <gbcore/model/device/gb_format.h>
#include <gbcore/model/product/gb_identify_listener.h>
#include <gbcore/model/device/gb_model_base.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/product/gb_product_config.h>
#include <gbcore/model/product/gb_product_operator.h>
#include <gbcore/model/device/gb_property.h>
#include <gbcore/model/device/gb_property_handler.h>
#include <gbcore/model/operation/gb_property_operation.h>
#include <gbcore/model/operation/gb_property_operations.h>
#include <gbcore/model/device/gb_property_observer.h>
#include <gbcore/model/product/gb_send.h>
#include <gbcore/model/device/gb_service.h>
#include <gbcore/model/device/gb_status.h>
#include <gbcore/model/device/gb_urn.h>
#include <gbcore/model/device/gb_value_list.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/xid/gb_xid3.h>

#endif /* GBCORE_MODEL_GB_MODEL_H */
