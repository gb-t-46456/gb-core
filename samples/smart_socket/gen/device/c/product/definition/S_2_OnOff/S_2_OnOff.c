#include "S_2_OnOff.h"
#include "product/definition/S_2_OnOff/properties/P_2_1_On.h"
#include "product/definition/S_2_OnOff/actions/A_2_1_Toggle.h"
#include "product/iid/IID.h"

GbService * S_2_OnOff(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_2_OnOff, "gb-t-46456", "on-off", 0x00000001, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:on-off:00000001:gb:smart-socket:1");
        GbService_SetDescription(thiz, "On-off");

        GbProperty *prop_1 = P_2_1_On();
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

    } while (false);

    return thiz;
}
