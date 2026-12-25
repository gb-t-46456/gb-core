#include "S_6_ChildLock.h"
#include "product/definition/S_6_ChildLock/properties/P_6_1_ChildLockStatus.h"
#include "product/iid/IID.h"

Service * S_6_ChildLock(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_6_ChildLock, "gb-t-46456", "child-lock", 0x00000002, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_6_1_ChildLockStatus();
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
