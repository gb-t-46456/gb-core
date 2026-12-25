#include "S_3_DisplayUnit.h"
#include "product/definition/S_3_DisplayUnit/properties/P_3_1_TemperatureUnit.h"
#include "product/iid/IID.h"

Service * S_3_DisplayUnit(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_3_DisplayUnit, "gb-t-46456", "display-unit", 0x00001000, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_3_1_TemperatureUnit();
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
