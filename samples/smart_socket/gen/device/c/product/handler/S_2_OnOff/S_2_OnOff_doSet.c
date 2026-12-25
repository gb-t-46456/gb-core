#include "S_2_OnOff_doSet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_2_1_On_doSet.h"

void S_2_OnOff_doSet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_2_1_On:
            P_2_1_On_doSet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
