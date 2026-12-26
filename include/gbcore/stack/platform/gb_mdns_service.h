#ifndef GBCORE_GB_MDNS_SERVICE_H
#define GBCORE_GB_MDNS_SERVICE_H

#include "gbcore/stack/mdns/gb_mdns.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Optional mDNS responder built on POSIX sockets / Winsock2 (gbudp target).
 * Binds UDP 5353 with address/port reuse so it can coexist with the system
 * mDNS responder, joins 224.0.0.251 on IPv4 interfaces, answers DNS-SD
 * queries for the active advertisement and re-announces it periodically.
 * MCU / RTOS targets skip this module and drive gb_mdns_encode_*() directly. */
typedef struct gb_mdns_service gb_mdns_service;

/* Returns NULL when port 5353 cannot be bound; error receives a short message. */
gb_mdns_service *gb_mdns_service_open(char *error, size_t error_cap);
/* Sends a goodbye packet for the active advertisement and closes the socket. */
void gb_mdns_service_close(gb_mdns_service *svc);
/* Publishes adv. When the advertisement changed (kind, port, IPv4 or TXT),
 * a goodbye for the old one is sent first. Announces immediately, again after
 * 1 second, then every GB_MDNS_ANNOUNCE_INTERVAL_MS. now_ms is the monotonic
 * millisecond clock (gb_platform_monotonic_ms()). */
bool gb_mdns_service_advertise(gb_mdns_service *svc,
                               const gb_mdns_advertisement *adv, uint64_t now_ms);
/* Withdraws the active advertisement (goodbye) and stops periodic announces. */
void gb_mdns_service_stop(gb_mdns_service *svc, uint64_t now_ms);
/* Non-blocking: drains pending queries and performs scheduled announcements.
 * Call from the application loop on every iteration. */
void gb_mdns_service_poll(gb_mdns_service *svc, uint64_t now_ms);
uint16_t gb_mdns_service_port(const gb_mdns_service *svc);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_MDNS_SERVICE_H */
