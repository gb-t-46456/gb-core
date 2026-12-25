#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "product/iid/IID.h"

void OnActionInvoke(GbActionOperation *o, void *product)
{
    (void) product;

    switch (o->aid.siid)
    {
        default:
            o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
