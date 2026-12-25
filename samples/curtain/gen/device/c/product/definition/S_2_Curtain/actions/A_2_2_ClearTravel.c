#include "A_2_2_ClearTravel.h"
#include "product/iid/IID.h"

GbAction * A_2_2_ClearTravel(void)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = GbAction_NewInstance(IID_2_2_ClearTravel, "gb-t-46456", "clear-travel", 0x0000396E, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbAction_SetTypeUrn(thiz, "urn:gb-t-46456:action:clear-travel:0000396e:gb:electric-curtain:1");
        GbAction_SetDescription(thiz, "Clear route");

    } while (false);

    return thiz;
}
