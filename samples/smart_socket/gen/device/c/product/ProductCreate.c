#include "product/definition/GbProduct_Gb_smartsocket.h"
#include "ProductCreate.h"

GbProduct * GbProduct_Create(const char *serialNumber)
{
    return GbProduct_Gb_smartsocket(serialNumber);
}
