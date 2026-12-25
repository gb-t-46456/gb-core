#include <gbcore/base/log/gb_log.h>
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>
#include "product/iid/IID.h"
#include "S_2_Curtain/S_2_Curtain_doInvoke.h"

void OnActionInvoke(GbActionOperation *o, void *product)
{
    switch (o->aid.siid)
    {
        case IID_2_Curtain:
            S_2_Curtain_doInvoke(o, (GbProduct *) product);
            break;

        default:
            o->status = GB_MODEL_STATUS_SERVICE_NOT_FOUND;
            break;
    }
}
