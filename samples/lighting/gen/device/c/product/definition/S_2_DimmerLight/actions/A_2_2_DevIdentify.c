#include "A_2_2_DevIdentify.h"
#include "product/iid/IID.h"

GbAction * A_2_2_DevIdentify(void)
{
    GbAction *thiz = NULL;

    do
    {
        thiz = GbAction_NewInstance(IID_2_2_DevIdentify, "gb-iish", "dev-identify", 0x00004A39, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbAction_SetTypeUrn(thiz, "urn:gb-iish:action:dev-identify:00004a39:gb:dimming-lighting:1");
        GbAction_SetDescription(thiz, "Device identification");

    } while (false);

    return thiz;
}
