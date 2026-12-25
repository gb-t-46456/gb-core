#include "P_2_1_On_doSet.h"
#include <tinycore/json_number.h>
#include <tinycore/json_string.h>
#include <tinycore/json_object.h>
#include <tinycore/json_value.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "impl/product_impl.h"

void P_2_1_On_doSet(PropertyOperation *o, Product *product)
{
    (void) product;

    set_2_1_On(o->value->data.boolean->value);
    o->status = IOT_STATUS_COMPLETED;
}
