#include "S_2_EnvironmentData.h"
#include "product/definition/S_2_EnvironmentData/properties/P_2_3_CurrentTemperature.h"
#include "product/definition/S_2_EnvironmentData/properties/P_2_4_CurrentHumidity.h"
#include "product/iid/IID.h"

GbService * S_2_EnvironmentData(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_2_EnvironmentData, "gb-t-46456", "environment-data", 0x00000006, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:environment-data:00000006:gb:temperature-humidity-sensor:1");
        GbService_SetDescription(thiz, "Environmental parameters");

        GbProperty *prop_3 = P_2_3_CurrentTemperature();
        if (prop_3 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_3) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        GbProperty *prop_4 = P_2_4_CurrentHumidity();
        if (prop_4 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_4) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
