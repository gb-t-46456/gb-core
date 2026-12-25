#include "P_2_6_DefaultPowerOnStatus_doSet.h"
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "impl/product_impl.h"

void P_2_6_DefaultPowerOnStatus_doSet(GbPropertyOperation *o, GbProduct *product)
{
    (void) product;

    set_2_6_DefaultPowerOnStatus((uint8_t) GbJsonNumber_GetInteger(o->value->data.number));
    o->status = GB_MODEL_STATUS_COMPLETED;
}
