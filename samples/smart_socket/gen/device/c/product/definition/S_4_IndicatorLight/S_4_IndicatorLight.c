#include "S_4_IndicatorLight.h"
#include "product/definition/S_4_IndicatorLight/properties/P_4_1_IndicatorLightOnOff.h"
#include "product/iid/IID.h"

GbService * S_4_IndicatorLight(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_4_IndicatorLight, "gb-t-46456", "indicator-light", 0x00000009, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:indicator-light:00000009:gb:smart-socket:1");
        GbService_SetDescription(thiz, "Indicator light");

        GbProperty *prop_1 = P_4_1_IndicatorLightOnOff();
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
