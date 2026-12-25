#include "S_2_Curtain.h"
#include "product/definition/S_2_Curtain/properties/P_2_1_WorkStatus.h"
#include "product/definition/S_2_Curtain/properties/P_2_2_MotorControl.h"
#include "product/definition/S_2_Curtain/properties/P_2_3_CurtainSpeed.h"
#include "product/definition/S_2_Curtain/properties/P_2_4_CurtainSpeedValue.h"
#include "product/definition/S_2_Curtain/properties/P_2_5_MotorReverse.h"
#include "product/definition/S_2_Curtain/properties/P_2_6_ManualMode.h"
#include "product/definition/S_2_Curtain/properties/P_2_7_CurrentPosition.h"
#include "product/definition/S_2_Curtain/properties/P_2_8_TargetPosition.h"
#include "product/definition/S_2_Curtain/properties/P_2_9_JogDirection.h"
#include "product/definition/S_2_Curtain/properties/P_2_10_TravelTime.h"
#include "product/definition/S_2_Curtain/properties/P_2_11_Angle.h"
#include "product/definition/S_2_Curtain/actions/A_2_1_CurtainControl.h"
#include "product/definition/S_2_Curtain/actions/A_2_2_ClearTravel.h"
#include "product/definition/S_2_Curtain/actions/A_2_3_AdjustTravel.h"
#include "product/definition/S_2_Curtain/actions/A_2_4_JogControl.h"
#include "product/iid/IID.h"

GbService * S_2_Curtain(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_2_Curtain, "gb-t-46456", "curtain", 0x00000700, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:curtain:00000700:gb:electric-curtain:1");
        GbService_SetDescription(thiz, "Curtain");

        GbProperty *prop_1 = P_2_1_WorkStatus();
        if (prop_1 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_1) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_2 = P_2_2_MotorControl();
        if (prop_2 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_2) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_3 = P_2_3_CurtainSpeed();
        if (prop_3 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_3) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_4 = P_2_4_CurtainSpeedValue();
        if (prop_4 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_4) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_5 = P_2_5_MotorReverse();
        if (prop_5 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_5) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_6 = P_2_6_ManualMode();
        if (prop_6 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_6) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_7 = P_2_7_CurrentPosition();
        if (prop_7 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_7) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_8 = P_2_8_TargetPosition();
        if (prop_8 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_8) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_9 = P_2_9_JogDirection();
        if (prop_9 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_9) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_10 = P_2_10_TravelTime();
        if (prop_10 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_10) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_11 = P_2_11_Angle();
        if (prop_11 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_11) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbAction *act_1 = A_2_1_CurtainControl();
        if (act_1 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->actions, act_1) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbAction *act_2 = A_2_2_ClearTravel();
        if (act_2 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->actions, act_2) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbAction *act_3 = A_2_3_AdjustTravel();
        if (act_3 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->actions, act_3) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbAction *act_4 = A_2_4_JogControl();
        if (act_4 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->actions, act_4) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
