#include <gbcore/base/container/gb_list.h>
#include "product/definition/S_1_DeviceInfo/S_1_DeviceInfo.h"
#include "product/definition/S_2_DimmerLight/S_2_DimmerLight.h"
#include "product/definition/S_3_FaultAlert/S_3_FaultAlert.h"
#include "product/handler/OnPropertyGet.h"
#include "product/handler/OnPropertySet.h"
#include "product/handler/OnActionInvoke.h"
#include "product/definition/GbProduct_Gb_dimminglighting.h"

GbProduct * GbProduct_Gb_dimminglighting(const char *serialNumber)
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
        GbProduct_SetTypeUrn(thiz, "urn:gb-t-46456:device:dimming-lighting:00000000:gb:dimming-lighting:1");
        GbProduct_SetDescription(thiz, "Dimmable Lighting");

        if (GbList_AddTail(&thiz->device.services, S_1_DeviceInfo()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_2_DimmerLight()) == NULL)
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
