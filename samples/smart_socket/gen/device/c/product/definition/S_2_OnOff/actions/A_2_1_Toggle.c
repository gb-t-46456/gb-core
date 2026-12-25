#include "A_2_1_Toggle.h"
#include "product/iid/IID.h"

Action * A_2_1_Toggle(void)
{
    Action *thiz = NULL;

    do
    {
        thiz = Action_NewInstance(IID_2_1_Toggle, "gb-t-46456", "toggle", 0x00000068, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}
