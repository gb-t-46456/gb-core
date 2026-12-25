#include "S_1_DeviceInfo.h"
#include "product/definition/S_1_DeviceInfo/properties/P_1_1_FirmVersion.h"
#include "product/iid/IID.h"

Service * S_1_DeviceInfo(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_1_DeviceInfo, "gb-t-46456", "device-info", 0x00000000, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_1_1_FirmVersion();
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
