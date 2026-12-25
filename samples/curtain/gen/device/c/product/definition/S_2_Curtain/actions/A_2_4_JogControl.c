#include "A_2_4_JogControl.h"
#include "product/iid/IID.h"

Action * A_2_4_JogControl(void)
{
    Action *thiz = NULL;

    do
    {
        thiz = Action_NewInstance(IID_2_4_JogControl, "gb-t-46456", "jog-control", 0x00003970, NULL);
        if (thiz == NULL)
        {
            break;
        }

        if (RET_FAILED(Action_InAddEx(thiz, IID_2_9_JogDirection, 0, 0)))
        {
            Action_Delete(thiz);
            thiz = NULL;
            break;
        }

    } while (false);

    return thiz;
}
