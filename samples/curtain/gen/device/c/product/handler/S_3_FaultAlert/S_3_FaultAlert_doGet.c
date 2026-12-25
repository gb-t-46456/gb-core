#include "S_3_FaultAlert_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_3_1_ErrList_doGet.h"

void S_3_FaultAlert_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_3_1_ErrList:
            P_3_1_ErrList_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
