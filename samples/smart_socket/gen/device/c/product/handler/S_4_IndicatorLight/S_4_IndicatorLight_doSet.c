#include "S_4_IndicatorLight_doSet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_4_1_IndicatorLightOnOff_doSet.h"

void S_4_IndicatorLight_doSet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_4_1_IndicatorLightOnOff:
            P_4_1_IndicatorLightOnOff_doSet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
