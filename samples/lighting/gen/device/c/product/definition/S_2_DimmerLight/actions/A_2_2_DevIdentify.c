#include "A_2_2_DevIdentify.h"
#include "product/iid/IID.h"

Action * A_2_2_DevIdentify(void)
{
    Action *thiz = NULL;

    do
    {
        thiz = Action_NewInstance(IID_2_2_DevIdentify, "gb-t-46456", "dev-identify", 0x00004A39, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}
