#include "S_6_ChildLock_doSet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_6_1_ChildLockStatus_doSet.h"

void S_6_ChildLock_doSet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_6_1_ChildLockStatus:
            P_6_1_ChildLockStatus_doSet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
