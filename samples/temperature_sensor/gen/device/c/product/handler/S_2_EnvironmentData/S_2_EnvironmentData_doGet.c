#include "S_2_EnvironmentData_doGet.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "properties/P_2_3_CurrentTemperature_doGet.h"
#include "properties/P_2_4_CurrentHumidity_doGet.h"

void S_2_EnvironmentData_doGet(PropertyOperation *o, Product *product)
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
            o->status = IOT_STATUS_PROPERTY_NOT_FOUND;
            break;
    }
}
