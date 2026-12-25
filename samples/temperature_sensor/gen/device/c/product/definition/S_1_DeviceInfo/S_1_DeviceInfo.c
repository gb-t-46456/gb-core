#include "S_1_DeviceInfo.h"
#include "product/definition/S_1_DeviceInfo/properties/P_1_1_FirmVersion.h"
#include "product/iid/IID.h"

GbService * S_1_DeviceInfo(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_1_DeviceInfo, "gb-t-46456", "device-info", 0x00000000, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:device-info:00000000:gb:temperature-humidity-sensor:1");
        GbService_SetDescription(thiz, "Product information");

        GbProperty *prop_1 = P_1_1_FirmVersion();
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
