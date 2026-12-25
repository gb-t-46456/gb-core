#include "S_4_IndicatorLight_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_4_1_IndicatorLightOnOff_doGet.h"

void S_4_IndicatorLight_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_4_1_IndicatorLightOnOff:
            P_4_1_IndicatorLightOnOff_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
