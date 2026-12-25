#include "S_5_PowerStatistics.h"
#include "product/definition/S_5_PowerStatistics/properties/P_5_1_CurrentPower.h"
#include "product/iid/IID.h"

Service * S_5_PowerStatistics(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_5_PowerStatistics, "gb-t-46456", "power-statistics", 0x00001402, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_5_1_CurrentPower();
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
