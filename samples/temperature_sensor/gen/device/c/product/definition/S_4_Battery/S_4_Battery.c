#include "S_4_Battery.h"
#include "product/definition/S_4_Battery/properties/P_4_2_Battery.h"
#include "product/iid/IID.h"

Service * S_4_Battery(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_4_Battery, "gb-t-46456", "battery", 0x00000005, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_2 = P_4_2_Battery();
        if (prop_2 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->properties, prop_2)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
