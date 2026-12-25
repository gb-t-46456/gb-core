#include "S_4_Battery.h"
#include "product/definition/S_4_Battery/properties/P_4_2_Battery.h"
#include "product/iid/IID.h"

GbService * S_4_Battery(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_4_Battery, "gb-t-46456", "battery", 0x00000005, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:battery:00000005:gb:temperature-humidity-sensor:1");
        GbService_SetDescription(thiz, "Battery");

        GbProperty *prop_2 = P_4_2_Battery();
        if (prop_2 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_2) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
