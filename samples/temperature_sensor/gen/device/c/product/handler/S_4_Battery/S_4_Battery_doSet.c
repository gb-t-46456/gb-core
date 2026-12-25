#include "S_4_Battery_doSet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>


void S_4_Battery_doSet(PropertyOperation *o, Product *product)
{
    (void) product;

    switch (o->pid.iid)
    {
        default:
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
