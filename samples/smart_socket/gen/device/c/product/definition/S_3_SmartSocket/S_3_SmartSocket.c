#include "S_3_SmartSocket.h"
#include "product/definition/S_3_SmartSocket/properties/P_3_1_DefaultPowerOnStatus.h"
#include "product/definition/S_3_SmartSocket/properties/P_3_2_AlarmType.h"
#include "product/iid/IID.h"

GbService * S_3_SmartSocket(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_3_SmartSocket, "gb-t-46456", "smart-socket", 0x00001401, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:smart-socket:00001401:gb:smart-socket:1");
        GbService_SetDescription(thiz, "Smart socket");

        GbProperty *prop_1 = P_3_1_DefaultPowerOnStatus();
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

        GbProperty *prop_2 = P_3_2_AlarmType();
        if (prop_2 == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->properties, prop_2) == NULL)
        {
            GbService_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
