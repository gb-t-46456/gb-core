#include <tinycore/tiny_list.h>
#include "product/definition/S_1_DeviceInfo/S_1_DeviceInfo.h"
#include "product/definition/S_2_OnOff/S_2_OnOff.h"
#include "product/definition/S_3_SmartSocket/S_3_SmartSocket.h"
#include "product/definition/S_4_IndicatorLight/S_4_IndicatorLight.h"
#include "product/definition/S_5_PowerStatistics/S_5_PowerStatistics.h"
#include "product/definition/S_6_ChildLock/S_6_ChildLock.h"
#include "product/handler/OnPropertyGet.h"
#include "product/handler/OnPropertySet.h"
#include "product/handler/OnActionInvoke.h"
#include "product/definition/Product_Gb_smartsocket.h"

Product * Product_Gb_smartsocket(const char *serialNumber)
{
    Product *thiz = NULL;

    do
    {
        thiz = Product_New();
        if (thiz == NULL)
        {
            break;
        }

        thiz->onGet = OnPropertyGet;
        thiz->onSet = OnPropertySet;
        thiz->onInvoke = OnActionInvoke;

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_1_DeviceInfo())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_2_OnOff())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_3_SmartSocket())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_4_IndicatorLight())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_5_PowerStatistics())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_6_ChildLock())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        (void) serialNumber;
    } while (false);

    return thiz;
}
