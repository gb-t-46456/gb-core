#include "S_2_DimmerLight_doInvoke.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "actions/A_2_1_Toggle_doInvoke.h"
#include "actions/A_2_2_DevIdentify_doInvoke.h"

void S_2_DimmerLight_doInvoke(ActionOperation *o, Product *product)
{
    switch (o->aid.iid)
    {
        case IID_2_1_Toggle:
            A_2_1_Toggle_doInvoke(o, product);
            break;

        case IID_2_2_DevIdentify:
            A_2_2_DevIdentify_doInvoke(o, product);
            break;

        default:
            o->status = IOT_STATUS_ACTION_NOT_FOUND;
            break;
    }
}
