#include "P_3_1_DefaultPowerOnStatus_doGet.h"
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "impl/product_impl.h"

void P_3_1_DefaultPowerOnStatus_doGet(GbPropertyOperation *o, GbProduct *product)
{
    (void) product;

    o->value = GbJsonValue_NewInteger((int32_t) get_3_1_DefaultPowerOnStatus());
    if (o->value != NULL)
    {
        o->status = GB_MODEL_STATUS_COMPLETED;
    }
    else
    {
        o->status = GB_MODEL_STATUS_INTERNAL_ERROR;
    }
}
