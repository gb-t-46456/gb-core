#include "S_4_IndicatorLight_doSet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_4_1_IndicatorLightOnOff_doSet.h"

void S_4_IndicatorLight_doSet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_4_1_IndicatorLightOnOff:
            P_4_1_IndicatorLightOnOff_doSet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
