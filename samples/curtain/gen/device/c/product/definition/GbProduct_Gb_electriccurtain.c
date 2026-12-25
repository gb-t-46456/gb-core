#include <gbcore/base/container/gb_list.h>
#include "product/definition/S_1_DeviceInfo/S_1_DeviceInfo.h"
#include "product/definition/S_2_Curtain/S_2_Curtain.h"
#include "product/definition/S_3_FaultAlert/S_3_FaultAlert.h"
#include "product/handler/OnPropertyGet.h"
#include "product/handler/OnPropertySet.h"
#include "product/handler/OnActionInvoke.h"
#include "product/definition/GbProduct_Gb_electriccurtain.h"

GbProduct * GbProduct_Gb_electriccurtain(const char *serialNumber)
{
    GbProduct *thiz = NULL;

    do
    {
        thiz = GbProduct_New();
        if (thiz == NULL)
        {
            break;
        }

        thiz->onGet = OnPropertyGet;
        thiz->onSet = OnPropertySet;
        thiz->onInvoke = OnActionInvoke;
        GbProduct_SetTypeUrn(thiz, "urn:gb-t-46456:device:electric-curtain:00003830:gb:electric-curtain:1");
        GbProduct_SetDescription(thiz, "Electric Curtain");

        if (GbList_AddTail(&thiz->device.services, S_1_DeviceInfo()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_2_Curtain()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_3_FaultAlert()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        (void) serialNumber;
    } while (false);

    return thiz;
}
