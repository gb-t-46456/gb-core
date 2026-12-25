#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "OnPropertySet.h"
#include "product/iid/IID.h"
#include "S_1_DeviceInfo/S_1_DeviceInfo_doSet.h"
#include "S_2_OnOff/S_2_OnOff_doSet.h"
#include "S_3_SmartSocket/S_3_SmartSocket_doSet.h"
#include "S_4_IndicatorLight/S_4_IndicatorLight_doSet.h"
#include "S_5_PowerStatistics/S_5_PowerStatistics_doSet.h"
#include "S_6_ChildLock/S_6_ChildLock_doSet.h"

void OnPropertySet(GbPropertyOperation *o, void *product)
{
    switch (o->pid.siid)
    {
        case IID_1_DeviceInfo:
            S_1_DeviceInfo_doSet(o, (GbProduct *) product);
            break;

        case IID_2_OnOff:
            S_2_OnOff_doSet(o, (GbProduct *) product);
            break;

        case IID_3_SmartSocket:
            S_3_SmartSocket_doSet(o, (GbProduct *) product);
            break;

        case IID_4_IndicatorLight:
            S_4_IndicatorLight_doSet(o, (GbProduct *) product);
            break;

        case IID_5_PowerStatistics:
            S_5_PowerStatistics_doSet(o, (GbProduct *) product);
            break;

        case IID_6_ChildLock:
            S_6_ChildLock_doSet(o, (GbProduct *) product);
            break;

        default:
            o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
