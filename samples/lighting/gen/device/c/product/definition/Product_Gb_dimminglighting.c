#include <tinycore/tiny_list.h>
#include "product/definition/S_1_DeviceInfo/S_1_DeviceInfo.h"
#include "product/definition/S_2_DimmerLight/S_2_DimmerLight.h"
#include "product/definition/S_3_FaultAlert/S_3_FaultAlert.h"
#include "product/handler/OnPropertyGet.h"
#include "product/handler/OnPropertySet.h"
#include "product/handler/OnActionInvoke.h"
#include "product/definition/Product_Gb_dimminglighting.h"

Product * Product_Gb_dimminglighting(const char *serialNumber)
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

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_2_DimmerLight())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        if (RET_FAILED(TinyList_AddTail(&thiz->device.services, S_3_FaultAlert())))
        {
            Product_Delete(thiz);
            thiz = NULL;
            break;
        }

        (void) serialNumber;
    } while (false);

    return thiz;
}
