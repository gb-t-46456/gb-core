#include "S_3_SmartSocket.h"
#include "product/definition/S_3_SmartSocket/properties/P_3_1_DefaultPowerOnStatus.h"
#include "product/definition/S_3_SmartSocket/properties/P_3_2_AlarmType.h"
#include "product/iid/IID.h"

Service * S_3_SmartSocket(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_3_SmartSocket, "gb-t-46456", "smart-socket", 0x00001401, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_3_1_DefaultPowerOnStatus();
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

        Property *prop_2 = P_3_2_AlarmType();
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
