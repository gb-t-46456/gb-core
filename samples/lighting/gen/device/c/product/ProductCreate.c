#include "product/definition/Product_Gb_dimminglighting.h"
#include "ProductCreate.h"

Product * Product_Create(const char *serialNumber)
{
    return Product_Gb_dimminglighting(serialNumber);
}
