#include "A_2_1_CurtainControl_doInvoke.h"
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

void A_2_1_CurtainControl_doInvoke(GbActionOperation *o, GbProduct *product)
{
    (void) product;

    GbArgumentOperation *arg_0 = GbActionOperation_GetIn(o, IID_2_2_MotorControl);
    uint8_t in_0 = 0;

    if (arg_0 != NULL && GbJsonArray_GetSize(&arg_0->values) > 0)
    {
        GbJsonValue *item = GbJsonArray_GetValue(&arg_0->values, 0);

        if (item == NULL)
        {
            o->status = GB_MODEL_STATUS_ACTION_IN_VALUE_INVALID;
            return;
        }

        in_0 = (uint8_t) GbJsonNumber_GetInteger(item->data.number);
    }

    invoke_2_1_CurtainControl((arg_0 != NULL ? &in_0 : NULL));
    o->status = GB_MODEL_STATUS_COMPLETED;

}
