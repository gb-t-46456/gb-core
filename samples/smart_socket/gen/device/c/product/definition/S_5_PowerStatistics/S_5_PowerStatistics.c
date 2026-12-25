#include "S_5_PowerStatistics.h"
#include "product/definition/S_5_PowerStatistics/properties/P_5_1_CurrentPower.h"
#include "product/iid/IID.h"

GbService * S_5_PowerStatistics(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_5_PowerStatistics, "gb-t-46456", "power-statistics", 0x00001402, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:power-statistics:00001402:gb:smart-socket:1");
        GbService_SetDescription(thiz, "Energy statistics");

        GbProperty *prop_1 = P_5_1_CurrentPower();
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

    } while (false);

    return thiz;
}
