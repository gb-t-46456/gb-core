#include "A_2_2_ClearTravel.h"
#include "product/iid/IID.h"

Action * A_2_2_ClearTravel(void)
{
    Action *thiz = NULL;

    do
    {
        thiz = Action_NewInstance(IID_2_2_ClearTravel, "gb-t-46456", "clear-travel", 0x0000396E, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}
