#include "S_2_EnvironmentData.h"
#include "product/definition/S_2_EnvironmentData/properties/P_2_3_CurrentTemperature.h"
#include "product/definition/S_2_EnvironmentData/properties/P_2_4_CurrentHumidity.h"
#include "product/iid/IID.h"

Service * S_2_EnvironmentData(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_2_EnvironmentData, "gb-t-46456", "environment-data", 0x00000006, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_3 = P_2_3_CurrentTemperature();
        if (prop_3 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_3)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        Property *prop_4 = P_2_4_CurrentHumidity();
        if (prop_4 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_4)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
