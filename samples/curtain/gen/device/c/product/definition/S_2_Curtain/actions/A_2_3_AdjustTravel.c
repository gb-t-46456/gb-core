#include "A_2_3_AdjustTravel.h"
#include "product/iid/IID.h"

Action * A_2_3_AdjustTravel(void)
{
    Action *thiz = NULL;

    do
    {
        thiz = Action_NewInstance(IID_2_3_AdjustTravel, "gb-t-46456", "adjust-travel", 0x0000396F, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}
