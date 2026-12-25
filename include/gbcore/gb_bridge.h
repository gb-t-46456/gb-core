#ifndef GBCORE_GB_BRIDGE_H
#define GBCORE_GB_BRIDGE_H

#include "gbcore/gb_model.h"
#include "gbcore/gb_server.h"

#include <tinyspec/typedef/product/product.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gb_bridge gb_bridge;

/* Creates (or obtains) the TinySpec Product for the given hex DID text.
 * For gb-device-generator output this is the generated Product_Create(). */
typedef Product *(*gb_bridge_product_factory_fn)(const char *did_text);

/* Binds a gb_server model to a TinySpec Product.
 *
 * The bridge:
 *  - forwards gb_server property reads/writes to the Product's generated
 *    onGet/onSet handlers and forwards remote writes into the generated
 *    setters;
 *  - routes every model action to the Product's generated invoke handler;
 *  - converts TinySpec properties-changed notifications into GB property
 *    updates/reports, and TinySpec event-occurred messages into GB events.
 *
 * The generated Product must be created by `factory` (for example
 * Product_Create) and must have its handlers installed. The caller must
 * destroy the bridge before destroying `server`. */
gb_bridge *gb_bridge_create(gb_server *server,
                            gb_bridge_product_factory_fn factory);
void gb_bridge_destroy(gb_bridge *bridge);

Product *gb_bridge_product(const gb_bridge *bridge);

/* Seeds the GB model with the current values returned by the Product's
 * generated getters, without emitting reports. Call this once after the
 * application has initialized its own state. */
bool gb_bridge_sync_properties(gb_bridge *bridge);

/* Asks the Product's getter for a property and emits a TinySpec
 * properties-changed notification; the bridge then updates the GB model and
 * reports the value to peers. Returns false when the property cannot be read
 * or is not notifiable. */
bool gb_bridge_notify_property(gb_bridge *bridge, uint8_t service_iid,
                               uint8_t property_iid);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_BRIDGE_H */
