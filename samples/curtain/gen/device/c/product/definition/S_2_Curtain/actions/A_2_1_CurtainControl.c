#include "A_2_1_CurtainControl.h"
#include "product/iid/IID.h"

Action * A_2_1_CurtainControl(void)
{
    Action *thiz = NULL;

    do
    {
        thiz = Action_NewInstance(IID_2_1_CurtainControl, "gb-t-46456", "curtain-control", 0x0000396D, NULL);
        if (thiz == NULL)
        {
            break;
        }

        if (RET_FAILED(Action_InAddEx(thiz, IID_2_2_MotorControl, 0, 0)))
        {
            Action_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
