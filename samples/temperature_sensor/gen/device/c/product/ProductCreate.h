#ifndef __ProductCreate_H__
#define __ProductCreate_H__

#include <tinycore/tiny_typedef.h>
#include <tinyspec/typedef/product/product.h>

TINY_BEGIN_DECLS

Product * Product_Create(const char *serialNumber);

TINY_END_DECLS

#endif /* __ProductCreate_H__ */
