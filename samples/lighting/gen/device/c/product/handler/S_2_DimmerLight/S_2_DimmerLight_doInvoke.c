#include "S_2_DimmerLight_doInvoke.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "actions/A_2_1_Toggle_doInvoke.h"
#include "actions/A_2_2_DevIdentify_doInvoke.h"

void S_2_DimmerLight_doInvoke(GbActionOperation *o, GbProduct *product)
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
            o->status = GB_MODEL_STATUS_ACTION_NOT_FOUND;
            break;
    }
}
