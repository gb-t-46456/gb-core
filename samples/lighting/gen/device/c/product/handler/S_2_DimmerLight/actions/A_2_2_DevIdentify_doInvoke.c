#include "A_2_2_DevIdentify_doInvoke.h"
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/portable/gb_alloc.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "product/iid/IID.h"
#include "impl/product_impl.h"

void A_2_2_DevIdentify_doInvoke(GbActionOperation *o, GbProduct *product)
{
    (void) product;


    invoke_2_2_DevIdentify();
    o->status = GB_MODEL_STATUS_COMPLETED;

}
