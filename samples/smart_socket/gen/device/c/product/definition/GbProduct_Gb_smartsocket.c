#include <gbcore/base/container/gb_list.h>
#include "product/definition/S_1_DeviceInfo/S_1_DeviceInfo.h"
#include "product/definition/S_2_OnOff/S_2_OnOff.h"
#include "product/definition/S_3_SmartSocket/S_3_SmartSocket.h"
#include "product/definition/S_4_IndicatorLight/S_4_IndicatorLight.h"
#include "product/definition/S_5_PowerStatistics/S_5_PowerStatistics.h"
#include "product/definition/S_6_ChildLock/S_6_ChildLock.h"
#include "product/handler/OnPropertyGet.h"
#include "product/handler/OnPropertySet.h"
#include "product/handler/OnActionInvoke.h"
#include "product/definition/GbProduct_Gb_smartsocket.h"

GbProduct * GbProduct_Gb_smartsocket(const char *serialNumber)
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
        GbProduct_SetTypeUrn(thiz, "urn:gb-t-46456:device:smart-socket:00006c30:gb:smart-socket:1");
        GbProduct_SetDescription(thiz, "Smart Socket");

        if (GbList_AddTail(&thiz->device.services, S_1_DeviceInfo()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_2_OnOff()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_3_SmartSocket()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_4_IndicatorLight()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_5_PowerStatistics()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_6_ChildLock()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        (void) serialNumber;
    } while (false);

    return thiz;
}
