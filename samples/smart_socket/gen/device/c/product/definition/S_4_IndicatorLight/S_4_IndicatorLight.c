#include "S_4_IndicatorLight.h"
#include "product/definition/S_4_IndicatorLight/properties/P_4_1_IndicatorLightOnOff.h"
#include "product/iid/IID.h"

Service * S_4_IndicatorLight(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_4_IndicatorLight, "gb-t-46456", "indicator-light", 0x00000009, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_4_1_IndicatorLightOnOff();
        if (prop_1 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_1)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
