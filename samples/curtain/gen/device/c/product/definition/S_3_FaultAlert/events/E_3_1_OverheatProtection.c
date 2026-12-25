#include "E_3_1_OverheatProtection.h"
#include "product/iid/IID.h"

GbEvent * E_3_1_OverheatProtection(void)
{
    GbEvent *thiz = NULL;

    do
    {
        thiz = GbEvent_NewInstance(IID_3_1_OverheatProtection, "gb-t-46456", "overheat-protection", 0x0000396E, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbEvent_SetTypeUrn(thiz, "urn:gb-t-46456:event:overheat-protection:0000396e:gb:electric-curtain:1");
        GbEvent_SetDescription(thiz, "Overtemperature protection");

    } while (false);

    return thiz;
}
