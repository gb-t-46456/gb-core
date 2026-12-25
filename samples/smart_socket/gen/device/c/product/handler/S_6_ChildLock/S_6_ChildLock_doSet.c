#include "S_6_ChildLock_doSet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_6_1_ChildLockStatus_doSet.h"

void S_6_ChildLock_doSet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_6_1_ChildLockStatus:
            P_6_1_ChildLockStatus_doSet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
