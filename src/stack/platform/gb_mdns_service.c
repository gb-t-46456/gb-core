#include "gbcore/stack/platform/gb_mdns_service.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
  #ifndef _WIN32_WINNT
    #define _WIN32_WINNT 0x0600
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #if defined(_MSC_VER)
    #pragma comment(lib, "ws2_32.lib")
  #endif
  typedef SOCKET gb_mdns_socket_t;
  #define GB_MDNS_INVALID_SOCKET INVALID_SOCKET
  #define gb_mdns_socket_close closesocket
  #define GB_MDNS_SOCK_ERRNO WSAGetLastError()
#else
  #include <errno.h>
  #include <fcntl.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  #if (defined(__APPLE__) || defined(__linux__) || defined(__unix__)) && !defined(ESP_PLATFORM)
    #include <ifaddrs.h>
    #include <net/if.h>
    #define GB_MDNS_HAVE_GETIFADDRS 1
  #endif
  typedef int gb_mdns_socket_t;
  #define GB_MDNS_INVALID_SOCKET (-1)
  #define gb_mdns_socket_close close
  #define GB_MDNS_SOCK_ERRNO errno
#endif

/* 224.0.0.251 in host byte order (mDNS IPv4 multicast group, RFC 6762). */
#define GB_MDNS_GROUP_ADDR 0xE00000FBu
#define GB_MDNS_PACKET_CAP 768u
#define GB_MDNS_POLL_PACKETS 16

struct gb_mdns_service {
    gb_mdns_socket_t fd;
    gb_mdns_advertisement adv;
    bool has_adv;
    bool second_pending;
    uint64_t second_announce_ms;
    uint64_t next_announce_ms;
#if defined(_WIN32)
    bool winsock_acquired;
#endif
};

#if defined(_WIN32)
static int g_mdns_winsock_refs;

static bool mdns_winsock_acquire(void)
{
    if (g_mdns_winsock_refs == 0) {
        WSADATA data;
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    }
    g_mdns_winsock_refs++;
    return true;
}

static void mdns_winsock_release(void)
{
    if (g_mdns_winsock_refs > 0) {
        g_mdns_winsock_refs--;
        if (g_mdns_winsock_refs == 0) WSACleanup();
    }
}
#endif

static void set_error(char *error, size_t error_cap, const char *text)
{
    if (error && error_cap > 0) {
        snprintf(error, error_cap, "%s", text ? text : "");
    }
}

static void join_multicast_groups(gb_mdns_socket_t fd)
{
    struct ip_mreq mreq;
    memset(&mreq, 0, sizeof(mreq));
    mreq.imr_multiaddr.s_addr = htonl(GB_MDNS_GROUP_ADDR);
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    bool joined = false;
#if defined(GB_MDNS_HAVE_GETIFADDRS)
    struct ifaddrs *ifas = NULL;
    if (getifaddrs(&ifas) == 0) {
        for (struct ifaddrs *ifa = ifas; ifa; ifa = ifa->ifa_next) {
            if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
            if (!(ifa->ifa_flags & IFF_UP) || !(ifa->ifa_flags & IFF_MULTICAST)) continue;
            const struct sockaddr_in *sin =
                (const struct sockaddr_in *)(const void *)ifa->ifa_addr;
            mreq.imr_interface = sin->sin_addr;
            if (setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                           (const char *)&mreq, (socklen_t)sizeof(mreq)) == 0)
                joined = true;
        }
        freeifaddrs(ifas);
    }
#endif
    if (!joined) {
        mreq.imr_interface.s_addr = htonl(INADDR_ANY);
        (void)setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                         (const char *)&mreq, (socklen_t)sizeof(mreq));
    }
}

static void configure_multicast(gb_mdns_socket_t fd)
{
#if defined(_WIN32)
    DWORD ttl = 255;
    DWORD loop = 1;
#else
    unsigned char ttl = 255;
    unsigned char loop = 1;
#endif
    (void)setsockopt(fd, IPPROTO_IP, IP_MULTICAST_TTL,
                     (const char *)&ttl, (socklen_t)sizeof(ttl));
    (void)setsockopt(fd, IPPROTO_IP, IP_MULTICAST_LOOP,
                     (const char *)&loop, (socklen_t)sizeof(loop));
    join_multicast_groups(fd);
}

static void set_nonblocking(gb_mdns_socket_t fd)
{
#if defined(_WIN32)
    u_long nonblocking = 1;
    (void)ioctlsocket(fd, FIONBIO, &nonblocking);
#else
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) (void)fcntl(fd, F_SETFL, flags | O_NONBLOCK);
#endif
}

gb_mdns_service *gb_mdns_service_open(char *error, size_t error_cap)
{
    set_error(error, error_cap, "");
#if defined(_WIN32)
    if (!mdns_winsock_acquire()) {
        set_error(error, error_cap, "WSAStartup failed");
        return NULL;
    }
#endif
    gb_mdns_service *svc = (gb_mdns_service *)calloc(1, sizeof(*svc));
    if (!svc) {
        set_error(error, error_cap, "out of memory");
#if defined(_WIN32)
        mdns_winsock_release();
#endif
        return NULL;
    }
    svc->fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (svc->fd == GB_MDNS_INVALID_SOCKET) {
        char msg[64];
        snprintf(msg, sizeof(msg), "socket failed (%d)", (int)GB_MDNS_SOCK_ERRNO);
        set_error(error, error_cap, msg);
        free(svc);
#if defined(_WIN32)
        mdns_winsock_release();
#endif
        return NULL;
    }
#if defined(_WIN32)
    svc->winsock_acquired = true;
#endif
    int yes = 1;
    (void)setsockopt(svc->fd, SOL_SOCKET, SO_REUSEADDR,
                     (const char *)&yes, (socklen_t)sizeof(yes));
#if defined(SO_REUSEPORT)
    /* Coexist with the system mDNS responder on macOS/BSD/Linux. */
    (void)setsockopt(svc->fd, SOL_SOCKET, SO_REUSEPORT,
                     (const char *)&yes, (socklen_t)sizeof(yes));
#endif
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)GB_MDNS_PORT);
    if (bind(svc->fd, (const struct sockaddr *)&addr, sizeof(addr)) != 0) {
        char msg[64];
        snprintf(msg, sizeof(msg), "bind 5353 failed (%d)", (int)GB_MDNS_SOCK_ERRNO);
        set_error(error, error_cap, msg);
        gb_mdns_socket_close(svc->fd);
#if defined(_WIN32)
        if (svc->winsock_acquired) mdns_winsock_release();
#endif
        free(svc);
        return NULL;
    }
    configure_multicast(svc->fd);
    set_nonblocking(svc->fd);
    return svc;
}

static void mdns_send_packet(gb_mdns_service *svc, const uint8_t *data, size_t len)
{
    if (!svc || !data || len == 0) return;
    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = htonl(GB_MDNS_GROUP_ADDR);
    dest.sin_port = htons((uint16_t)GB_MDNS_PORT);
#if defined(_WIN32)
    (void)sendto(svc->fd, (const char *)data, (int)len, 0,
                 (const struct sockaddr *)&dest, (int)sizeof(dest));
#else
    (void)sendto(svc->fd, (const void *)data, len, 0,
                 (const struct sockaddr *)&dest, (socklen_t)sizeof(dest));
#endif
}

static void send_advertisement(gb_mdns_service *svc,
                               const gb_mdns_advertisement *adv, bool goodbye)
{
    uint8_t packet[GB_MDNS_PACKET_CAP];
    size_t len = goodbye
                     ? gb_mdns_encode_goodbye(adv, packet, sizeof(packet))
                     : gb_mdns_encode_announcement(adv, packet, sizeof(packet));
    if (len > 0) mdns_send_packet(svc, packet, len);
}

static bool advertisement_equal(const gb_mdns_advertisement *a,
                                const gb_mdns_advertisement *b)
{
    return a->kind == b->kind && a->port == b->port &&
           memcmp(a->ipv4, b->ipv4, sizeof(a->ipv4)) == 0 &&
           strcmp(a->service_type, b->service_type) == 0 &&
           strcmp(a->instance_name, b->instance_name) == 0 &&
           strcmp(a->host_name, b->host_name) == 0 &&
           a->txt_len == b->txt_len &&
           memcmp(a->txt, b->txt, a->txt_len) == 0;
}

bool gb_mdns_service_advertise(gb_mdns_service *svc,
                               const gb_mdns_advertisement *adv, uint64_t now_ms)
{
    if (!svc || !adv || adv->kind == GB_MDNS_KIND_NONE) return false;
    if (svc->has_adv && advertisement_equal(&svc->adv, adv)) return true;
    if (svc->has_adv) send_advertisement(svc, &svc->adv, true);
    svc->adv = *adv;
    svc->has_adv = true;
    send_advertisement(svc, &svc->adv, false);
    svc->second_pending = true;
    svc->second_announce_ms = now_ms + 1000u;
    svc->next_announce_ms = now_ms + (uint64_t)GB_MDNS_ANNOUNCE_INTERVAL_MS;
    return true;
}

void gb_mdns_service_stop(gb_mdns_service *svc, uint64_t now_ms)
{
    (void)now_ms;
    if (!svc) return;
    if (svc->has_adv) send_advertisement(svc, &svc->adv, true);
    svc->has_adv = false;
    svc->second_pending = false;
}

void gb_mdns_service_poll(gb_mdns_service *svc, uint64_t now_ms)
{
    if (!svc) return;
    uint8_t input[1500];
    for (int i = 0; i < GB_MDNS_POLL_PACKETS; i++) {
        struct sockaddr_in from;
        socklen_t from_len = (socklen_t)sizeof(from);
        memset(&from, 0, sizeof(from));
#if defined(_WIN32)
        int received = recvfrom(svc->fd, (char *)input, (int)sizeof(input), 0,
                                (struct sockaddr *)&from, &from_len);
#else
        ssize_t received_raw = recvfrom(svc->fd, input, sizeof(input), 0,
                                        (struct sockaddr *)&from, &from_len);
        int received = received_raw > 0x7FFFFFFF ? 0x7FFFFFFF : (int)received_raw;
#endif
        if (received <= 0) break;
        if (!svc->has_adv) continue;
        uint8_t output[GB_MDNS_PACKET_CAP];
        size_t len = gb_mdns_encode_response(&svc->adv, input, (size_t)received,
                                             output, sizeof(output));
        if (len > 0) mdns_send_packet(svc, output, len);
    }
    if (!svc->has_adv) return;
    if (svc->second_pending && now_ms >= svc->second_announce_ms) {
        svc->second_pending = false;
        send_advertisement(svc, &svc->adv, false);
    }
    if (now_ms >= svc->next_announce_ms) {
        svc->next_announce_ms = now_ms + (uint64_t)GB_MDNS_ANNOUNCE_INTERVAL_MS;
        send_advertisement(svc, &svc->adv, false);
    }
}

uint16_t gb_mdns_service_port(const gb_mdns_service *svc)
{
    return svc ? (uint16_t)GB_MDNS_PORT : 0;
}

void gb_mdns_service_close(gb_mdns_service *svc)
{
    if (!svc) return;
    if (svc->has_adv) send_advertisement(svc, &svc->adv, true);
    if (svc->fd != GB_MDNS_INVALID_SOCKET) gb_mdns_socket_close(svc->fd);
#if defined(_WIN32)
    if (svc->winsock_acquired) mdns_winsock_release();
#endif
    free(svc);
}
