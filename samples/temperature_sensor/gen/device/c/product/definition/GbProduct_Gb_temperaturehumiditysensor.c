#include <gbcore/base/container/gb_list.h>
#include "product/definition/S_1_DeviceInfo/S_1_DeviceInfo.h"
#include "product/definition/S_2_EnvironmentData/S_2_EnvironmentData.h"
#include "product/definition/S_3_DisplayUnit/S_3_DisplayUnit.h"
#include "product/definition/S_4_Battery/S_4_Battery.h"
#include "product/handler/OnPropertyGet.h"
#include "product/handler/OnPropertySet.h"
#include "product/handler/OnActionInvoke.h"
#include "product/definition/GbProduct_Gb_temperaturehumiditysensor.h"

GbProduct * GbProduct_Gb_temperaturehumiditysensor(const char *serialNumber)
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
        GbProduct_SetTypeUrn(thiz, "urn:gb-t-46456:device:temperature-humidity-sensor:00005730:gb:temperature-humidity-sensor:1");
        GbProduct_SetDescription(thiz, "Temperature & Humidity Sensor");

        if (GbList_AddTail(&thiz->device.services, S_1_DeviceInfo()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_2_EnvironmentData()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_3_DisplayUnit()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (GbList_AddTail(&thiz->device.services, S_4_Battery()) == NULL)
        {
            GbProduct_Delete(thiz);
            thiz = NULL;
            break;
        }

        (void) serialNumber;
    } while (false);

    return thiz;
}
