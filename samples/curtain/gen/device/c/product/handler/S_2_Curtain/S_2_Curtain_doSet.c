#include "S_2_Curtain_doSet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_2_3_CurtainSpeed_doSet.h"
#include "properties/P_2_4_CurtainSpeedValue_doSet.h"
#include "properties/P_2_5_MotorReverse_doSet.h"
#include "properties/P_2_6_ManualMode_doSet.h"
#include "properties/P_2_8_TargetPosition_doSet.h"
#include "properties/P_2_11_Angle_doSet.h"

void S_2_Curtain_doSet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_2_3_CurtainSpeed:
            P_2_3_CurtainSpeed_doSet(o, product);
            break;

        case IID_2_4_CurtainSpeedValue:
            P_2_4_CurtainSpeedValue_doSet(o, product);
            break;

        case IID_2_5_MotorReverse:
            P_2_5_MotorReverse_doSet(o, product);
            break;

        case IID_2_6_ManualMode:
            P_2_6_ManualMode_doSet(o, product);
            break;

        case IID_2_8_TargetPosition:
            P_2_8_TargetPosition_doSet(o, product);
            break;

        case IID_2_11_Angle:
            P_2_11_Angle_doSet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
