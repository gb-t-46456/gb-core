#include "S_2_Curtain_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_2_1_WorkStatus_doGet.h"
#include "properties/P_2_3_CurtainSpeed_doGet.h"
#include "properties/P_2_4_CurtainSpeedValue_doGet.h"
#include "properties/P_2_5_MotorReverse_doGet.h"
#include "properties/P_2_6_ManualMode_doGet.h"
#include "properties/P_2_7_CurrentPosition_doGet.h"
#include "properties/P_2_8_TargetPosition_doGet.h"
#include "properties/P_2_10_TravelTime_doGet.h"
#include "properties/P_2_11_Angle_doGet.h"

void S_2_Curtain_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_2_1_WorkStatus:
            P_2_1_WorkStatus_doGet(o, product);
            break;

        case IID_2_3_CurtainSpeed:
            P_2_3_CurtainSpeed_doGet(o, product);
            break;

        case IID_2_4_CurtainSpeedValue:
            P_2_4_CurtainSpeedValue_doGet(o, product);
            break;

        case IID_2_5_MotorReverse:
            P_2_5_MotorReverse_doGet(o, product);
            break;

        case IID_2_6_ManualMode:
            P_2_6_ManualMode_doGet(o, product);
            break;

        case IID_2_7_CurrentPosition:
            P_2_7_CurrentPosition_doGet(o, product);
            break;

        case IID_2_8_TargetPosition:
            P_2_8_TargetPosition_doGet(o, product);
            break;

        case IID_2_10_TravelTime:
            P_2_10_TravelTime_doGet(o, product);
            break;

        case IID_2_11_Angle:
            P_2_11_Angle_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
