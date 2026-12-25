#include "S_2_OnOff.h"
#include "product/definition/S_2_OnOff/properties/P_2_1_On.h"
#include "product/definition/S_2_OnOff/actions/A_2_1_Toggle.h"
#include "product/iid/IID.h"

Service * S_2_OnOff(void)
{
    Service *thiz = NULL;

    do
    {
        thiz = Service_NewInstance(IID_2_OnOff, "gb-t-46456", "on-off", 0x00000001, NULL);
        if (thiz == NULL)
        {
            break;
        }

        Property *prop_1 = P_2_1_On();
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

        Action *act_1 = A_2_1_Toggle();
        if (act_1 == NULL)
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->actions, act_1)))
        {
            Service_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
