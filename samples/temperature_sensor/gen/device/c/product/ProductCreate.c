#include "product/definition/GbProduct_Gb_temperaturehumiditysensor.h"
#include "ProductCreate.h"

GbProduct * GbProduct_Create(const char *serialNumber)
{
    return GbProduct_Gb_temperaturehumiditysensor(serialNumber);
}
