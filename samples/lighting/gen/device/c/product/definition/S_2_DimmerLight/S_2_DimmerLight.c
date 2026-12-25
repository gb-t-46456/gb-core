#include "S_2_DimmerLight.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_1_LightOnOff.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_2_Brightness.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_3_LightOnGradientTime.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_4_LightOffGradientTime.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_5_TransTime.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_6_DefaultPowerOnStatus.h"
#include "product/definition/S_2_DimmerLight/properties/P_2_7_WallSwitchEnabled.h"
#include "product/definition/S_2_DimmerLight/actions/A_2_1_Toggle.h"
#include "product/definition/S_2_DimmerLight/actions/A_2_2_DevIdentify.h"
#include "product/iid/IID.h"

GbService * S_2_DimmerLight(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_2_DimmerLight, "gb-t-46456", "dimmer-light", 0x000007D1, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:dimmer-light:000007d1:gb:dimming-lighting:1");
        GbService_SetDescription(thiz, "Dimmable light");

        GbProperty *prop_1 = P_2_1_LightOnOff();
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

        GbProperty *prop_2 = P_2_2_Brightness();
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

        GbProperty *prop_3 = P_2_3_LightOnGradientTime();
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

        GbProperty *prop_4 = P_2_4_LightOffGradientTime();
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

        GbProperty *prop_5 = P_2_5_TransTime();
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

        GbProperty *prop_6 = P_2_6_DefaultPowerOnStatus();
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

        GbProperty *prop_7 = P_2_7_WallSwitchEnabled();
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

        GbAction *act_1 = A_2_1_Toggle();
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

        GbAction *act_2 = A_2_2_DevIdentify();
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

    } while (false);

    return thiz;
}
