#include <tinycore/tiny_log.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "OnPropertyGet.h"
#include "product/iid/IID.h"
#include "S_1_DeviceInfo/S_1_DeviceInfo_doGet.h"
#include "S_2_DimmerLight/S_2_DimmerLight_doGet.h"
#include "S_3_FaultAlert/S_3_FaultAlert_doGet.h"

void OnPropertyGet(PropertyOperation *o, void *product)
{
    switch (o->pid.siid)
    {
        case IID_1_DeviceInfo:
            S_1_DeviceInfo_doGet(o, (Product *) product);
            break;

        case IID_2_DimmerLight:
            S_2_DimmerLight_doGet(o, (Product *) product);
            break;

        case IID_3_FaultAlert:
            S_3_FaultAlert_doGet(o, (Product *) product);
            break;

        default:
            o->status = IOT_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
