#include "S_3_FaultAlert.h"
#include "product/definition/S_3_FaultAlert/properties/P_3_1_ErrList.h"
#include "product/iid/IID.h"

Service * S_3_FaultAlert(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_3_FaultAlert, "gb-t-46456", "fault-alert", 0x000007D7, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_3_1_ErrList();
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
