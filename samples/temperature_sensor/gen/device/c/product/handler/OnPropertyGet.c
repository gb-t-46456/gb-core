#include <tinycore/tiny_log.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "OnPropertyGet.h"
#include "product/iid/IID.h"
#include "S_1_DeviceInfo/S_1_DeviceInfo_doGet.h"
#include "S_2_EnvironmentData/S_2_EnvironmentData_doGet.h"
#include "S_3_DisplayUnit/S_3_DisplayUnit_doGet.h"
#include "S_4_Battery/S_4_Battery_doGet.h"

void OnPropertyGet(PropertyOperation *o, void *product)
{
    switch (o->pid.siid)
    {
        case IID_1_DeviceInfo:
            S_1_DeviceInfo_doGet(o, (Product *) product);
            break;

        case IID_2_EnvironmentData:
            S_2_EnvironmentData_doGet(o, (Product *) product);
            break;

        case IID_3_DisplayUnit:
            S_3_DisplayUnit_doGet(o, (Product *) product);
            break;

        case IID_4_Battery:
            S_4_Battery_doGet(o, (Product *) product);
            break;

        default:
            o->status = IOT_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
