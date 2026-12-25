#include "S_2_OnOff_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_2_1_On_doGet.h"

void S_2_OnOff_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_2_1_On:
            P_2_1_On_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
