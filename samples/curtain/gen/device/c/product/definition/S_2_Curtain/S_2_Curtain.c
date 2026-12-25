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

Service * S_2_Curtain(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_2_Curtain, "gb-t-46456", "curtain", 0x00000700, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_2_1_WorkStatus();
        if (prop_1 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_1)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_2 = P_2_2_MotorControl();
        if (prop_2 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_2)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_3 = P_2_3_CurtainSpeed();
        if (prop_3 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_3)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_4 = P_2_4_CurtainSpeedValue();
        if (prop_4 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_4)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_5 = P_2_5_MotorReverse();
        if (prop_5 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_5)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_6 = P_2_6_ManualMode();
        if (prop_6 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_6)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_7 = P_2_7_CurrentPosition();
        if (prop_7 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_7)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_8 = P_2_8_TargetPosition();
        if (prop_8 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_8)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_9 = P_2_9_JogDirection();
        if (prop_9 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_9)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_10 = P_2_10_TravelTime();
        if (prop_10 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_10)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_11 = P_2_11_Angle();
        if (prop_11 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_11)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Action *act_1 = A_2_1_CurtainControl();
        if (act_1 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->actions, act_1)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Action *act_2 = A_2_2_ClearTravel();
        if (act_2 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->actions, act_2)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Action *act_3 = A_2_3_AdjustTravel();
        if (act_3 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->actions, act_3)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Action *act_4 = A_2_4_JogControl();
        if (act_4 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->actions, act_4)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
