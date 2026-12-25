#include "S_4_Battery_doGet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_4_2_Battery_doGet.h"

void S_4_Battery_doGet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_4_2_Battery:
            P_4_2_Battery_doGet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
