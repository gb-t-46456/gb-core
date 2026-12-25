#include "A_2_3_AdjustTravel_doInvoke.h"
#include <tinycore/json_array.h>
#include <tinycore/json_number.h>
#include <tinycore/json_object.h>
#include <tinycore/json_string.h>
#include <tinycore/json_value.h>
#include <tinycore/tiny_alloc.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "product/iid/IID.h"
#include "impl/product_impl.h"

void A_2_3_AdjustTravel_doInvoke(ActionOperation *o, Product *product)
{
    (void) product;


    invoke_2_3_AdjustTravel();
    o->status = IOT_STATUS_COMPLETED;

}
