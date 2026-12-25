#include <tinycore/tiny_log.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "product/iid/IID.h"
#include "S_2_DimmerLight/S_2_DimmerLight_doInvoke.h"

void OnActionInvoke(ActionOperation *o, void *product)
{
    switch (o->aid.siid)
    {
        case IID_2_DimmerLight:
            S_2_DimmerLight_doInvoke(o, (Product *) product);
            break;

        default:
            o->status = IOT_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
