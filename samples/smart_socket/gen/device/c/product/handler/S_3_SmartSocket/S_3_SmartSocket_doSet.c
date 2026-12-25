#include "S_3_SmartSocket_doSet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_3_1_DefaultPowerOnStatus_doSet.h"

void S_3_SmartSocket_doSet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_3_1_DefaultPowerOnStatus:
            P_3_1_DefaultPowerOnStatus_doSet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
