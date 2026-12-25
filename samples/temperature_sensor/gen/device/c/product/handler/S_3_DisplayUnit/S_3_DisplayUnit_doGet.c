#include "S_3_DisplayUnit_doGet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_3_1_TemperatureUnit_doGet.h"

void S_3_DisplayUnit_doGet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_3_1_TemperatureUnit:
            P_3_1_TemperatureUnit_doGet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
