#include <tinycore/tiny_log.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "OnPropertyGet.h"
#include "product/iid/IID.h"
#include "S_1_DeviceInfo/S_1_DeviceInfo_doGet.h"
#include "S_2_OnOff/S_2_OnOff_doGet.h"
#include "S_3_SmartSocket/S_3_SmartSocket_doGet.h"
#include "S_4_IndicatorLight/S_4_IndicatorLight_doGet.h"
#include "S_5_PowerStatistics/S_5_PowerStatistics_doGet.h"
#include "S_6_ChildLock/S_6_ChildLock_doGet.h"

void OnPropertyGet(PropertyOperation *o, void *product)
{
    switch (o->pid.siid)
    {
        case IID_1_DeviceInfo:
            S_1_DeviceInfo_doGet(o, (Product *) product);
            break;

        case IID_2_OnOff:
            S_2_OnOff_doGet(o, (Product *) product);
            break;

        case IID_3_SmartSocket:
            S_3_SmartSocket_doGet(o, (Product *) product);
            break;

        case IID_4_IndicatorLight:
            S_4_IndicatorLight_doGet(o, (Product *) product);
            break;

        case IID_5_PowerStatistics:
            S_5_PowerStatistics_doGet(o, (Product *) product);
            break;

        case IID_6_ChildLock:
            S_6_ChildLock_doGet(o, (Product *) product);
            break;

        default:
            o->status = IOT_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
