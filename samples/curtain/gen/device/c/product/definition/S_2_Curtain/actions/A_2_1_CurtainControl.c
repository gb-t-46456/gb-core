#include "A_2_1_CurtainControl.h"
#include "product/iid/IID.h"

GbAction * A_2_1_CurtainControl(void)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = GbAction_NewInstance(IID_2_1_CurtainControl, "gb-t-46456", "curtain-control", 0x0000396D, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbAction_SetTypeUrn(thiz, "urn:gb-t-46456:action:curtain-control:0000396d:gb:electric-curtain:1");
        GbAction_SetDescription(thiz, "Open/close control");

        if (GB_RET_FAILED(GbAction_InAddEx(thiz, IID_2_2_MotorControl, 0, 0)))
        {
            GbAction_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
