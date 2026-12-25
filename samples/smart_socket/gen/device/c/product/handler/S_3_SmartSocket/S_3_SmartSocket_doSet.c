#include "S_3_SmartSocket_doSet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_3_1_DefaultPowerOnStatus_doSet.h"

void S_3_SmartSocket_doSet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_3_1_DefaultPowerOnStatus:
            P_3_1_DefaultPowerOnStatus_doSet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
