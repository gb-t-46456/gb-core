#include "S_4_Battery_doSet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>


void S_4_Battery_doSet(GbPropertyOperation *o, GbProduct *product)
{
    (void) product;

    switch (o->pid.iid)
    {
        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
