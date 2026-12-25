#include "S_3_SmartSocket_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_3_1_DefaultPowerOnStatus_doGet.h"
#include "properties/P_3_2_AlarmType_doGet.h"

void S_3_SmartSocket_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_3_1_DefaultPowerOnStatus:
            P_3_1_DefaultPowerOnStatus_doGet(o, product);
            break;

        case IID_3_2_AlarmType:
            P_3_2_AlarmType_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
