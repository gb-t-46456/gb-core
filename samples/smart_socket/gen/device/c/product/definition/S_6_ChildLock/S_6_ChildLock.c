#include "S_6_ChildLock.h"
#include "product/definition/S_6_ChildLock/properties/P_6_1_ChildLockStatus.h"
#include "product/iid/IID.h"

GbService * S_6_ChildLock(void)
{
    GbService *thiz = NULL;

    do
    {
        thiz = GbService_NewInstance(IID_6_ChildLock, "gb-t-46456", "child-lock", 0x00000002, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbService_SetTypeUrn(thiz, "urn:gb-t-46456:service:child-lock:00000002:gb:smart-socket:1");
        GbService_SetDescription(thiz, "Child lock");

        GbProperty *prop_1 = P_6_1_ChildLockStatus();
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
