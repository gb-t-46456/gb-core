#include "product/definition/GbProduct_Gb_dimminglighting.h"
#include "ProductCreate.h"

GbProduct * GbProduct_Create(const char *serialNumber)
{
    return GbProduct_Gb_dimminglighting(serialNumber);
}
