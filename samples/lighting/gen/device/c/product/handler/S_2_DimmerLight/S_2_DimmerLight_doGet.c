#include "S_2_DimmerLight_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_2_1_LightOnOff_doGet.h"
#include "properties/P_2_2_Brightness_doGet.h"
#include "properties/P_2_3_LightOnGradientTime_doGet.h"
#include "properties/P_2_4_LightOffGradientTime_doGet.h"
#include "properties/P_2_5_TransTime_doGet.h"
#include "properties/P_2_6_DefaultPowerOnStatus_doGet.h"
#include "properties/P_2_7_WallSwitchEnabled_doGet.h"

void S_2_DimmerLight_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_2_1_LightOnOff:
            P_2_1_LightOnOff_doGet(o, product);
            break;

        case IID_2_2_Brightness:
            P_2_2_Brightness_doGet(o, product);
            break;

        case IID_2_3_LightOnGradientTime:
            P_2_3_LightOnGradientTime_doGet(o, product);
            break;

        case IID_2_4_LightOffGradientTime:
            P_2_4_LightOffGradientTime_doGet(o, product);
            break;

        case IID_2_5_TransTime:
            P_2_5_TransTime_doGet(o, product);
            break;

        case IID_2_6_DefaultPowerOnStatus:
            P_2_6_DefaultPowerOnStatus_doGet(o, product);
            break;

        case IID_2_7_WallSwitchEnabled:
            P_2_7_WallSwitchEnabled_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
