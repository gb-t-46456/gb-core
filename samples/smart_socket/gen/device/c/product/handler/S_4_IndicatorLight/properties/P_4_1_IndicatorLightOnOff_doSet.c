#include "P_4_1_IndicatorLightOnOff_doSet.h"
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "impl/product_impl.h"

void P_4_1_IndicatorLightOnOff_doSet(GbPropertyOperation *o, GbProduct *product)
{
    (void) product;

    set_4_1_IndicatorLightOnOff(o->value->data.boolean->value);
    o->status = GB_MODEL_STATUS_COMPLETED;
}
