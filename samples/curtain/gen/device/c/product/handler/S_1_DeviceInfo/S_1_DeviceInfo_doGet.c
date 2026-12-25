#include "S_1_DeviceInfo_doGet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_1_1_FirmVersion_doGet.h"

void S_1_DeviceInfo_doGet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_1_1_FirmVersion:
            P_1_1_FirmVersion_doGet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
