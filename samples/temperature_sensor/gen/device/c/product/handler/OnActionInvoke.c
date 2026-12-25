#include <tinycore/tiny_log.h>
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>
#include "product/iid/IID.h"

void OnActionInvoke(ActionOperation *o, void *product)
{
    (void) product;

    switch (o->aid.siid)
    {
        default:
            o->status = IOT_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
