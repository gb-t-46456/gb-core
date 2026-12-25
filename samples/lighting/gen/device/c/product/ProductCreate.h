#ifndef __ProductCreate_H__
#define __ProductCreate_H__

#include <gbcore/base/gb_base.h>
#include <gbcore/model/product/gb_product.h>

GB_BEGIN_DECLS

GbProduct * GbProduct_Create(const char *serialNumber);

GB_END_DECLS

#endif /* __ProductCreate_H__ */
