#include "S_2_EnvironmentData_doGet.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "properties/P_2_3_CurrentTemperature_doGet.h"
#include "properties/P_2_4_CurrentHumidity_doGet.h"

void S_2_EnvironmentData_doGet(GbPropertyOperation *o, GbProduct *product)
{
    switch (o->pid.iid)
    {
        case IID_2_3_CurrentTemperature:
            P_2_3_CurrentTemperature_doGet(o, product);
            break;

        case IID_2_4_CurrentHumidity:
            P_2_4_CurrentHumidity_doGet(o, product);
            break;

        default:
            o->status = GB_MODEL_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
