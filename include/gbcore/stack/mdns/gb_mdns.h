#ifndef GBCORE_GB_MDNS_H
#define GBCORE_GB_MDNS_H

#include "gbcore/stack/server/gb_server.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* DNS-SD / mDNS advertisement for Part 1 §8.1.1.5.
 *
 * This module only builds and parses DNS wire messages (pure C99, no socket).
 * Ports join multicast 224.0.0.251:5353 themselves and feed received queries
 * to gb_mdns_encode_response(), or use the optional gb_mdns_service wrapper
 * (gb_mdns_service.h, gbudp target) which implements the full responder. */

#define GB_MDNS_PORT 5353u
#define GB_MDNS_TTL_SEC 120u
#define GB_MDNS_ANNOUNCE_INTERVAL_MS 60000u

#define GB_MDNS_SERVICE_UNASSOCIATED "_ISp._udp"
#define GB_MDNS_SERVICE_ASSOCIATED "_ISo._udp"

typedef enum gb_mdns_kind {
    GB_MDNS_KIND_NONE = 0,
    GB_MDNS_KIND_UNASSOCIATED, /* _ISp._udp, waiting for association */
    GB_MDNS_KIND_ASSOCIATED    /* _ISo._udp, at least one ACL record */
} gb_mdns_kind;

typedef struct gb_mdns_advertisement {
    gb_mdns_kind kind;
    char service_type[16];   /* "_ISp._udp" / "_ISo._udp" */
    char instance_name[32];  /* DID hex (22 lowercase chars) */
    char host_name[32];      /* 12 hex + ".local" */
    uint8_t ipv4[4];         /* all zero omits the A record */
    uint16_t port;
    uint16_t txt_len;
    uint8_t txt[512];        /* RFC 6763 TXT RDATA */
} gb_mdns_advertisement;

/* Fills the advertisement matching the server state, mirroring
 * GBDeviceServer.refreshAdvertisement() in iish-core-swift:
 * ACL non-empty -> associated (_ISo); else window open -> unassociated (_ISp);
 * else nothing to advertise and false is returned (out->kind = NONE). */
bool gb_mdns_advertisement_from_server(const gb_server *server, uint16_t port,
                                       const uint8_t ipv4[4],
                                       gb_mdns_advertisement *out);

/* Encodes a response to a DNS query. Returns the message length, or 0 when
 * the packet is invalid, is itself a response, or asks for unrelated names. */
size_t gb_mdns_encode_response(const gb_mdns_advertisement *adv,
                               const uint8_t *query, size_t query_len,
                               uint8_t *out, size_t out_cap);

/* Unsolicited announcement (PTR/SRV/TXT/A in the answer section). */
size_t gb_mdns_encode_announcement(const gb_mdns_advertisement *adv,
                                   uint8_t *out, size_t out_cap);

/* Goodbye message: the same records with TTL 0. */
size_t gb_mdns_encode_goodbye(const gb_mdns_advertisement *adv,
                              uint8_t *out, size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_MDNS_H */
