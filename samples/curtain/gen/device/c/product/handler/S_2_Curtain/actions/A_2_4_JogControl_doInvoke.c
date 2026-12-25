#include "A_2_4_JogControl_doInvoke.h"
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

void A_2_4_JogControl_doInvoke(ActionOperation *o, Product *product)
{
    (void) product;

    ArgumentOperation *arg_0 = ActionOperation_GetIn(o, IID_2_9_JogDirection);
    uint8_t in_0 = 0;

    if (arg_0 != NULL && JsonArray_GetSize(&arg_0->values) > 0)
    {
        JsonValue *item = JsonArray_GetValue(&arg_0->values, 0);

        if (item == NULL)
        {
            o->status = IOT_STATUS_ACTION_IN_VALUE_INVALID;
            return;
        }

        in_0 = (uint8_t) JsonNumber_GetInteger(item->data.number);
    }

    invoke_2_4_JogControl((arg_0 != NULL ? &in_0 : NULL));
    o->status = IOT_STATUS_COMPLETED;

}
