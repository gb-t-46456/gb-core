#include "S_3_DisplayUnit.h"
#include "product/definition/S_3_DisplayUnit/properties/P_3_1_TemperatureUnit.h"
#include "product/iid/IID.h"

GbService * S_3_DisplayUnit(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_3_DisplayUnit, "gb-t-46456", "display-unit", 0x00001000, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:display-unit:00001000:gb:temperature-humidity-sensor:1");
        GbService_SetDescription(thiz, "Product display unit");

        GbProperty *prop_1 = P_3_1_TemperatureUnit();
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
