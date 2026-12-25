#include "A_2_1_Toggle.h"
#include "product/iid/IID.h"

GbAction * A_2_1_Toggle(void)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = GbAction_NewInstance(IID_2_1_Toggle, "gb-t-46456", "toggle", 0x00000068, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbAction_SetTypeUrn(thiz, "urn:gb-t-46456:action:toggle:00000068:gb:dimming-lighting:1");
        GbAction_SetDescription(thiz, "On-off state toggle");

    } while (false);

    return thiz;
}
