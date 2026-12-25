#include "gbcore/stack/platform/gb_udp.h"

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
  typedef SOCKET gb_socket_t;
  #define GB_INVALID_SOCKET INVALID_SOCKET
  #define gb_socket_close closesocket
  #define GB_SOCK_ERRNO WSAGetLastError()
#else
  #include <errno.h>
  #include <fcntl.h>
  #include <netinet/in.h>
  #include <sys/select.h>
  #include <sys/socket.h>
  #include <unistd.h>
  #if (defined(__APPLE__) || defined(__linux__) || defined(__unix__)) && !defined(ESP_PLATFORM)
    #include <ifaddrs.h>
    #include <net/if.h>
    #define GB_UDP_HAVE_GETIFADDRS 1
  #endif
  typedef int gb_socket_t;
  #define GB_INVALID_SOCKET (-1)
  #define gb_socket_close close
  #define GB_SOCK_ERRNO errno
#endif

struct gb_udp_socket {
    gb_socket_t fd;
    bool ipv6;
    uint16_t port;
#if defined(_WIN32)
    bool winsock_acquired;
#endif
};

#if defined(_WIN32)
static int g_winsock_refs;

static bool winsock_acquire(void)
{
    if (g_winsock_refs == 0) {
        WSADATA data;
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    }
    g_winsock_refs++;
    return true;
}

static void winsock_release(void)
{
    if (g_winsock_refs > 0) {
        g_winsock_refs--;
        if (g_winsock_refs == 0) WSACleanup();
    }
}
#endif

static void set_error(char *error, size_t error_cap, const char *text)
{
    if (error && error_cap > 0) {
        snprintf(error, error_cap, "%s", text ? text : "");
    }
}

gb_udp_socket *gb_udp_open(uint16_t port, bool ipv6, char *error, size_t error_cap)
{
    set_error(error, error_cap, "");
#if defined(_WIN32)
    if (!winsock_acquire()) {
        set_error(error, error_cap, "WSAStartup failed");
        return NULL;
    }
#endif
    gb_udp_socket *sock = (gb_udp_socket *)calloc(1, sizeof(*sock));
    if (!sock) {
        set_error(error, error_cap, "out of memory");
#if defined(_WIN32)
        winsock_release();
#endif
        return NULL;
    }
    sock->fd = socket(ipv6 ? AF_INET6 : AF_INET, SOCK_DGRAM, 0);
    if (sock->fd == GB_INVALID_SOCKET) {
        char msg[64];
        snprintf(msg, sizeof(msg), "socket failed (%d)", (int)GB_SOCK_ERRNO);
        set_error(error, error_cap, msg);
        free(sock);
#if defined(_WIN32)
        winsock_release();
#endif
        return NULL;
    }
    sock->ipv6 = ipv6;

    int yes = 1;
    (void)setsockopt(sock->fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, (socklen_t)sizeof(yes));
    if (ipv6) {
        int v6only = 1;
        (void)setsockopt(sock->fd, IPPROTO_IPV6, IPV6_V6ONLY, (const char *)&v6only, (socklen_t)sizeof(v6only));
        struct sockaddr_in6 addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin6_family = AF_INET6;
        addr.sin6_addr = in6addr_any;
        addr.sin6_port = htons(port);
        if (bind(sock->fd, (const struct sockaddr *)&addr, sizeof(addr)) != 0) {
            char msg[64];
            snprintf(msg, sizeof(msg), "bind failed (%d)", (int)GB_SOCK_ERRNO);
            set_error(error, error_cap, msg);
            gb_socket_close(sock->fd);
            free(sock);
#if defined(_WIN32)
            winsock_release();
#endif
            return NULL;
        }
    } else {
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(port);
        if (bind(sock->fd, (const struct sockaddr *)&addr, sizeof(addr)) != 0) {
            char msg[64];
            snprintf(msg, sizeof(msg), "bind failed (%d)", (int)GB_SOCK_ERRNO);
            set_error(error, error_cap, msg);
            gb_socket_close(sock->fd);
            free(sock);
#if defined(_WIN32)
            winsock_release();
#endif
            return NULL;
        }
    }

    struct sockaddr_storage bound;
    socklen_t bound_len = sizeof(bound);
    memset(&bound, 0, sizeof(bound));
    if (getsockname(sock->fd, (struct sockaddr *)&bound, &bound_len) == 0) {
        if (bound.ss_family == AF_INET6)
            sock->port = ntohs(((const struct sockaddr_in6 *)&bound)->sin6_port);
        else
            sock->port = ntohs(((const struct sockaddr_in *)&bound)->sin_port);
    }
#if defined(_WIN32)
    sock->winsock_acquired = true;
#endif
    return sock;
}

void gb_udp_close(gb_udp_socket *sock)
{
    if (!sock) return;
    if (sock->fd != GB_INVALID_SOCKET) gb_socket_close(sock->fd);
#if defined(_WIN32)
    if (sock->winsock_acquired) winsock_release();
#endif
    free(sock);
}

uint16_t gb_udp_local_port(const gb_udp_socket *sock)
{
    return sock ? sock->port : 0;
}

int gb_udp_receive(gb_udp_socket *sock, gb_peer *from, uint8_t *buffer,
                   size_t capacity, int timeout_ms)
{
    if (!sock || !buffer) return -1;
    fd_set read_set;
    FD_ZERO(&read_set);
    FD_SET(sock->fd, &read_set);
    struct timeval tv;
    struct timeval *tv_ptr = NULL;
    if (timeout_ms >= 0) {
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        tv_ptr = &tv;
    }
    int ready = select((int)sock->fd + 1, &read_set, NULL, NULL, tv_ptr);
    if (ready == 0) return 0;
    if (ready < 0) {
#if !defined(_WIN32)
        if (errno == EINTR) return 0;
#endif
        return -1;
    }
    struct sockaddr_storage addr;
    socklen_t addr_len = sizeof(addr);
    memset(&addr, 0, sizeof(addr));
#if defined(_WIN32)
    int received = recvfrom(sock->fd, (char *)buffer, (int)capacity, 0,
                            (struct sockaddr *)&addr, &addr_len);
#else
    ssize_t received_raw = recvfrom(sock->fd, (char *)buffer, capacity, 0,
                                    (struct sockaddr *)&addr, &addr_len);
    int received = received_raw > 0x7FFFFFFF ? 0x7FFFFFFF : (int)received_raw;
#endif
    if (received <= 0) return -1;
    if (from) {
        memset(from, 0, sizeof(*from));
        if (addr.ss_family == AF_INET6) {
            const struct sockaddr_in6 *in6 = (const struct sockaddr_in6 *)&addr;
            memcpy(from->address, &in6->sin6_addr, 16);
            from->port = ntohs(in6->sin6_port);
            from->is_ipv6 = true;
        } else if (addr.ss_family == AF_INET) {
            const struct sockaddr_in *in = (const struct sockaddr_in *)&addr;
            memcpy(from->address, &in->sin_addr, 4);
            from->port = ntohs(in->sin_port);
            from->is_ipv6 = false;
        }
    }
    return received;
}

bool gb_udp_send(gb_udp_socket *sock, const gb_peer *to,
                 const uint8_t *data, size_t len)
{
    if (!sock || !to || !data) return false;
    struct sockaddr_storage addr;
    socklen_t addr_len;
    memset(&addr, 0, sizeof(addr));
    if (to->is_ipv6) {
        struct sockaddr_in6 *in6 = (struct sockaddr_in6 *)&addr;
        in6->sin6_family = AF_INET6;
        memcpy(&in6->sin6_addr, to->address, 16);
        in6->sin6_port = htons(to->port);
        addr_len = (socklen_t)sizeof(*in6);
        if (!sock->ipv6) return false;
    } else {
        struct sockaddr_in *in = (struct sockaddr_in *)&addr;
        in->sin_family = AF_INET;
        memcpy(&in->sin_addr, to->address, 4);
        in->sin_port = htons(to->port);
        addr_len = (socklen_t)sizeof(*in);
        if (sock->ipv6) return false;
    }
#if defined(_WIN32)
    int sent = sendto(sock->fd, (const char *)data, (int)len, 0,
                      (const struct sockaddr *)&addr, addr_len);
    return sent >= 0 && (size_t)sent == len;
#else
    ssize_t sent = sendto(sock->fd, (const char *)data, len, 0,
                          (const struct sockaddr *)&addr, addr_len);
    return sent >= 0 && (size_t)sent == len;
#endif
}

#if defined(GB_UDP_HAVE_GETIFADDRS)
static int ipv4_candidate_score(const struct sockaddr_in *addr, unsigned int flags)
{
    if (!(flags & IFF_UP) || (flags & IFF_LOOPBACK) || (flags & IFF_POINTOPOINT)) return 0;
    uint32_t ip = ntohl(addr->sin_addr.s_addr);
    if (ip == 0) return 0;
    uint8_t first = (uint8_t)(ip >> 24);
    uint8_t second = (uint8_t)(ip >> 16);
    if (first == 127) return 0;
    if (first == 169 && second == 254) return 1; /* link-local */
    if (first == 10 || (first == 172 && second >= 16 && second <= 31) ||
        (first == 192 && second == 168)) return 3;  /* RFC 1918 LAN */
    return 2;
}
#endif

bool gb_udp_local_ipv4(char *out, size_t out_cap)
{
    if (!out || out_cap == 0) return false;
    out[0] = '\0';
#if defined(GB_UDP_HAVE_GETIFADDRS)
    {
        struct ifaddrs *ifas = NULL;
        if (getifaddrs(&ifas) == 0) {
            const struct sockaddr_in *best = NULL;
            int best_score = 0;
            for (struct ifaddrs *ifa = ifas; ifa; ifa = ifa->ifa_next) {
                if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
                const struct sockaddr_in *sin = (const struct sockaddr_in *)ifa->ifa_addr;
                int score = ipv4_candidate_score(sin, ifa->ifa_flags);
                if (score > best_score) {
                    best_score = score;
                    best = sin;
                }
            }
            if (best) {
                const uint8_t *b = (const uint8_t *)&best->sin_addr;
                snprintf(out, out_cap, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
            }
            freeifaddrs(ifas);
            if (out[0] != '\0') return true;
        }
    }
#endif
#if defined(_WIN32)
    if (!winsock_acquire()) return false;
#endif
    gb_socket_t fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == GB_INVALID_SOCKET) {
#if defined(_WIN32)
        winsock_release();
#endif
        return false;
    }
    /* TEST-NET-1 address; connect() on UDP only selects a local interface. */
    struct sockaddr_in remote;
    memset(&remote, 0, sizeof(remote));
    remote.sin_family = AF_INET;
    remote.sin_port = htons(9);
    remote.sin_addr.s_addr = htonl(0xC0000201u);
    bool ok = false;
    if (connect(fd, (const struct sockaddr *)&remote, sizeof(remote)) == 0) {
        struct sockaddr_in local;
        socklen_t local_len = sizeof(local);
        memset(&local, 0, sizeof(local));
        if (getsockname(fd, (struct sockaddr *)&local, &local_len) == 0 &&
            local.sin_family == AF_INET) {
            const uint8_t *b = (const uint8_t *)&local.sin_addr;
            snprintf(out, out_cap, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
            ok = out[0] != '\0' && strcmp(out, "0.0.0.0") != 0;
        }
    }
    gb_socket_close(fd);
#if defined(_WIN32)
    winsock_release();
#endif
    return ok;
}
