#include "E_3_1_OverheatProtection.h"
#include "product/iid/IID.h"

Event * E_3_1_OverheatProtection(void)
{
    Event *thiz = NULL;

    do
    {
        thiz = Event_NewInstance(IID_3_1_OverheatProtection, "gb-t-46456", "overheat-protection", 0x0000396E, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}
