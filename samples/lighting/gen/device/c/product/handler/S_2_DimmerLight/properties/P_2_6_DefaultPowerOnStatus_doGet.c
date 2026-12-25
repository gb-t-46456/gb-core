#include "P_2_6_DefaultPowerOnStatus_doGet.h"
#include <tinycore/json_object.h>
#include <tinycore/json_number.h>
#include <tinycore/json_string.h>
#include <tinycore/json_value.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "impl/product_impl.h"

void P_2_6_DefaultPowerOnStatus_doGet(PropertyOperation *o, Product *product)
{
    (void) product;

    o->value = JsonValue_NewInteger((int32_t) get_2_6_DefaultPowerOnStatus());
    if (o->value != NULL)
    {
        o->status = IOT_STATUS_COMPLETED;
    }
    else
    {
        o->status = IOT_STATUS_INTERNAL_ERROR;
    }
}
