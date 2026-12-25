#include "S_3_FaultAlert.h"
#include "product/definition/S_3_FaultAlert/properties/P_3_1_ErrList.h"
#include "product/definition/S_3_FaultAlert/events/E_3_1_OverheatProtection.h"
#include "product/iid/IID.h"

GbService * S_3_FaultAlert(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_3_FaultAlert, "gb-t-46456", "fault-alert", 0x00000703, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:fault-alert:00000703:gb:electric-curtain:1");
        GbService_SetDescription(thiz, "Faults and alerts");

        GbProperty *prop_1 = P_3_1_ErrList();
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

        GbEvent *evt_1 = E_3_1_OverheatProtection();
        if (evt_1 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->events, evt_1) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
