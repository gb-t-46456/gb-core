#include "S_5_PowerStatistics_doGet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_5_1_CurrentPower_doGet.h"

void S_5_PowerStatistics_doGet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_5_1_CurrentPower:
            P_5_1_CurrentPower_doGet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
