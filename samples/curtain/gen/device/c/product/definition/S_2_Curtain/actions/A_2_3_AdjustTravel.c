#include "A_2_3_AdjustTravel.h"
#include "product/iid/IID.h"

GbAction * A_2_3_AdjustTravel(void)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = GbAction_NewInstance(IID_2_3_AdjustTravel, "gb-iish", "adjust-travel", 0x0000396F, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbAction_SetTypeUrn(thiz, "urn:gb-iish:action:adjust-travel:0000396f:gb:electric-curtain:1");
        GbAction_SetDescription(thiz, "Calibration stroke");

    } while (false);

    return thiz;
}
