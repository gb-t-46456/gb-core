#ifndef GBCORE_GB_UDP_H
#define GBCORE_GB_UDP_H

#include "gbcore/stack/server/gb_server.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Minimal cross-platform UDP socket adapter (POSIX sockets / Winsock2).
 * Device stacks that use another network stack (lwIP, FreeRTOS+TCP, Zephyr)
 * can skip this module and feed gb_server_handle_datagram() directly. */
typedef struct gb_udp_socket gb_udp_socket;

/* Binds INADDR_ANY (or in6addr_any when ipv6 is true). port 0 selects an
 * ephemeral port, which can be read with gb_udp_local_port(). */
gb_udp_socket *gb_udp_open(uint16_t port, bool ipv6, char *error, size_t error_cap);
void gb_udp_close(gb_udp_socket *sock);
uint16_t gb_udp_local_port(const gb_udp_socket *sock);

/* Returns bytes received (> 0), 0 on timeout, or -1 on error. */
int gb_udp_receive(gb_udp_socket *sock, gb_peer *from, uint8_t *buffer,
                   size_t capacity, int timeout_ms);
bool gb_udp_send(gb_udp_socket *sock, const gb_peer *to,
                 const uint8_t *data, size_t len);

/* Best-effort local IPv4 address discovery (no packets are sent). */
bool gb_udp_local_ipv4(char *out, size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_UDP_H */
