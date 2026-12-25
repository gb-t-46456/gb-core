#include "S_2_DimmerLight_doSet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_2_1_LightOnOff_doSet.h"
#include "properties/P_2_2_Brightness_doSet.h"
#include "properties/P_2_3_LightOnGradientTime_doSet.h"
#include "properties/P_2_4_LightOffGradientTime_doSet.h"
#include "properties/P_2_5_TransTime_doSet.h"
#include "properties/P_2_6_DefaultPowerOnStatus_doSet.h"
#include "properties/P_2_7_WallSwitchEnabled_doSet.h"

void S_2_DimmerLight_doSet(PropertyOperation *o, Product *product)
{
    switch (o->pid.iid)
    {
        case IID_2_1_LightOnOff:
            P_2_1_LightOnOff_doSet(o, product);
            break;

        case IID_2_2_Brightness:
            P_2_2_Brightness_doSet(o, product);
            break;

        case IID_2_3_LightOnGradientTime:
            P_2_3_LightOnGradientTime_doSet(o, product);
            break;

        case IID_2_4_LightOffGradientTime:
            P_2_4_LightOffGradientTime_doSet(o, product);
            break;

        case IID_2_5_TransTime:
            P_2_5_TransTime_doSet(o, product);
            break;

        case IID_2_6_DefaultPowerOnStatus:
            P_2_6_DefaultPowerOnStatus_doSet(o, product);
            break;

        case IID_2_7_WallSwitchEnabled:
            P_2_7_WallSwitchEnabled_doSet(o, product);
            break;

        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
