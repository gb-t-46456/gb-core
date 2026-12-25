#ifndef GBCORE_GB_DEVICE_H
#define GBCORE_GB_DEVICE_H

#include "gbcore/stack/server/gb_server.h"

#include <gbcore/model/gb_model.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gb_device gb_device;

/* Creates the generated GbProduct for the given hex DID text.
 * For gb-device-generator output this is the generated GbProduct_Create(). */
typedef GbProduct *(*gb_device_product_factory_fn)(const char *did_text);

/* Device integration entry point. This is the only supported way to attach
 * a generated device to gb-core:
 *
 *  - `factory` is the GbProduct factory generated from model.json
 *    (GbProduct_Create);
 *  - `server_user` and `send` are used by the GB server for network I/O.
 *
 * The call creates the GB server, binds it to the generated GbProduct and
 * installs the generated callbacks:
 *  - property reads/writes go to the Product's generated onGet/onSet
 *    handlers (implemented in product_impl.c);
 *  - every model action is routed to the generated invoke handler;
 *  - GbProduct properties-changed notifications become GB property
 *    updates/reports, and event-occurred messages become GB events.
 *
 * The returned device owns the server and product. Use gb_device_server()
 * for handle_datagram()/tick() and call gb_device_destroy() to release the
 * device, generated GbProduct and owned server together. */
gb_device *gb_device_create(const gb_server_config *config,
                            gb_device_product_factory_fn factory,
                            void *server_user,
                            gb_server_send_fn send);
void gb_device_destroy(gb_device *device);

/* Returns the GB server owned by a device created with
 * gb_device_create(). */
gb_server *gb_device_server(const gb_device *device);

GbProduct *gb_device_product(const gb_device *device);

/* Seeds the GB model with the current values returned by the Product's
 * generated getters, without emitting reports. Call this once after the
 * application has initialized its own state. */
bool gb_device_sync_properties(gb_device *device);

/* Asks the Product's getter for a property and emits a GbProduct
 * properties-changed notification; the device then updates the GB model and
 * reports the value to peers. Returns false when the property cannot be read
 * or is not notifiable. */
bool gb_device_notify_property(gb_device *device, uint8_t service_iid,
                               uint8_t property_iid);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_DEVICE_H */
