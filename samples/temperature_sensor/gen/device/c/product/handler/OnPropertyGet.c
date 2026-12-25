#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "OnPropertyGet.h"
#include "product/iid/IID.h"
#include "S_1_DeviceInfo/S_1_DeviceInfo_doGet.h"
#include "S_2_EnvironmentData/S_2_EnvironmentData_doGet.h"
#include "S_3_DisplayUnit/S_3_DisplayUnit_doGet.h"
#include "S_4_Battery/S_4_Battery_doGet.h"

void OnPropertyGet(GbPropertyOperation *o, void *product)
{
    switch (o->pid.siid)
    {
        case IID_1_DeviceInfo:
            S_1_DeviceInfo_doGet(o, (GbProduct *) product);
            break;

        case IID_2_EnvironmentData:
            S_2_EnvironmentData_doGet(o, (GbProduct *) product);
            break;

        case IID_3_DisplayUnit:
            S_3_DisplayUnit_doGet(o, (GbProduct *) product);
            break;

        case IID_4_Battery:
            S_4_Battery_doGet(o, (GbProduct *) product);
            break;

        default:
            o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
