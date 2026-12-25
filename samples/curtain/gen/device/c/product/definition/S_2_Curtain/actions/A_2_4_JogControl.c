#include "A_2_4_JogControl.h"
#include "product/iid/IID.h"

GbAction * A_2_4_JogControl(void)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = GbAction_NewInstance(IID_2_4_JogControl, "gb-t-46456", "jog-control", 0x00003970, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbAction_SetTypeUrn(thiz, "urn:gb-t-46456:action:jog-control:00003970:gb:electric-curtain:1");
        GbAction_SetDescription(thiz, "Jog control");

        if (GB_RET_FAILED(GbAction_InAddEx(thiz, IID_2_9_JogDirection, 0, 0)))
        {
            GbAction_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
