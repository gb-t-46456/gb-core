#include "gb_sample.h"

#include "gbcore/stack/crypto/gb_crypto.h"
#include "gbcore/stack/mdns/gb_mdns.h"
#include "gbcore/stack/platform/gb_mdns_service.h"
#include "gbcore/stack/platform/gb_platform.h"
#include "gbcore/stack/platform/gb_udp.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

#define GB_SAMPLE_QR_PAGE_URL "https://gb-iish.github.io/iish-core/qrcode.html"

static volatile sig_atomic_t g_stop_requested = 0;

static void handle_signal(int sig)
{
    (void)sig;
    g_stop_requested = 1;
}

typedef struct sample_runtime {
    const gb_sample_device *device;
    gb_udp_socket *udp;
    gb_mdns_service *mdns;
    gb_mdns_kind mdns_kind;
    uint8_t mdns_ipv4[4];
    bool mdns_dirty;
    bool mdns_window_open;
    uint32_t mdns_acl_count;
    gb_credentials credentials;
    bool has_credentials;
    bool show_debug;
} sample_runtime;

static void sample_log(void *user, gb_log_level level, const char *category,
                       const char *title, const char *detail, const char *peer_text)
{
    sample_runtime *rt = (sample_runtime *)user;
    if (level == GB_LOG_DEBUG && (!rt || !rt->show_debug)) return;
    static const char *const level_names[] = { "DEBUG", "INFO ", "WARN ", "ERROR" };
    const char *level_name = (level >= GB_LOG_DEBUG && level <= GB_LOG_ERROR)
                                 ? level_names[level] : "LOG  ";
    uint64_t ms = gb_platform_monotonic_ms();
    printf("[%llu.%03u] %s [%s] %s", (unsigned long long)(ms / 1000),
           (unsigned)(ms % 1000), level_name, category ? category : "-",
           title ? title : "");
    if (detail && detail[0]) printf(" - %s", detail);
    if (peer_text && peer_text[0]) printf(" (%s)", peer_text);
    printf("\n");
    fflush(stdout);
}

static void sample_state(void *user)
{
    sample_runtime *rt = (sample_runtime *)user;
    if (!rt || !rt->device) return;
    rt->mdns_dirty = true;
}

static bool parse_ipv4(const char *text, uint8_t out[4])
{
    if (!text || !*text) return false;
    unsigned values[4] = { 0, 0, 0, 0 };
    const char *p = text;
    for (int i = 0; i < 4; i++) {
        if (*p < '0' || *p > '9') return false;
        unsigned value = 0;
        int digits = 0;
        while (*p >= '0' && *p <= '9') {
            value = value * 10u + (unsigned)(*p - '0');
            if (value > 255u || ++digits > 3) return false;
            p++;
        }
        values[i] = value;
        if (i < 3) {
            if (*p != '.') return false;
            p++;
        }
    }
    if (*p != '\0') return false;
    for (int i = 0; i < 4; i++) out[i] = (uint8_t)values[i];
    return true;
}

/* Re-advertises _ISp/_ISo whenever the ACL or association window changed,
 * mirroring GBDeviceServer.refreshAdvertisement() in iish-core-swift. */
static void sample_mdns_refresh(sample_runtime *rt, gb_server *server,
                                uint16_t port)
{
    if (!rt->mdns || !server) return;
    gb_server_snapshot snap;
    gb_server_snapshot_get(server, 0, &snap);
    if (!rt->mdns_dirty && snap.window_open == rt->mdns_window_open &&
        snap.acl_count == (size_t)rt->mdns_acl_count)
        return;
    rt->mdns_dirty = false;
    rt->mdns_window_open = snap.window_open;
    rt->mdns_acl_count = (uint32_t)snap.acl_count;
    uint64_t now = gb_platform_monotonic_ms();
    gb_mdns_advertisement adv;
    gb_mdns_kind previous = rt->mdns_kind;
    if (gb_mdns_advertisement_from_server(server, port, rt->mdns_ipv4, &adv) &&
        gb_mdns_service_advertise(rt->mdns, &adv, now)) {
        rt->mdns_kind = adv.kind;
        if (adv.kind != previous) {
            char title[64];
            char detail[96];
            snprintf(title, sizeof(title), "发布 %s 服务", adv.service_type);
            snprintf(detail, sizeof(detail), "%s:%u", adv.instance_name,
                     (unsigned)adv.port);
            sample_log(rt, GB_LOG_INFO, "mDNS", title, detail, NULL);
        }
    } else {
        gb_mdns_service_stop(rt->mdns, now);
        rt->mdns_kind = GB_MDNS_KIND_NONE;
        if (previous != GB_MDNS_KIND_NONE) {
            sample_log(rt, GB_LOG_INFO, "mDNS", "停止 mDNS 通告", "", NULL);
        }
    }
}

static void sample_send(void *user, const gb_peer *to, const uint8_t *data, size_t len)
{
    sample_runtime *rt = (sample_runtime *)user;
    if (!rt || !rt->udp) return;
    if (!gb_udp_send(rt->udp, to, data, len)) {
        char peer_text[80];
        gb_peer_format(to, peer_text, sizeof(peer_text));
        fprintf(stderr, "udp send to %s failed\n", peer_text);
    }
}

static void print_usage(const char *program)
{
    printf("Usage: %s [options]\n"
           "  --port N            UDP listen port (default 0 = ephemeral)\n"
           "  --host ADDR         advertised LAN address (default: auto detect)\n"
           "  --passcode CODE     11-character E.1.7 static passcode\n"
           "  --did HEX           22 hex digit device DID\n"
           "  --credentials FILE  JSON credentials for attestation (optional)\n"
           "  --qr-url URL        QR display page URL (default: "
           GB_SAMPLE_QR_PAGE_URL ")\n"
           "  --no-window         start with the association window closed\n"
           "  --window SECONDS    association window duration (default 600)\n"
           "  --no-mdns           disable mDNS advertisement (_ISp/_ISo)\n"
           "  --no-timed          disable timed command validation\n"
           "  --no-auto-report    disable automatic property change reports\n"
           "  --verbose           print debug logs\n"
           "  --help              show this help\n",
           program ? program : "gb-sample");
}

static bool read_file(const char *path, char **out_text)
{
    *out_text = NULL;
    FILE *file = fopen(path, "rb");
    if (!file) return false;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return false; }
    long size = ftell(file);
    if (size < 0 || size > 4 * 1024 * 1024) { fclose(file); return false; }
    if (fseek(file, 0, SEEK_SET) != 0) { fclose(file); return false; }
    char *buffer = (char *)malloc((size_t)size + 1);
    if (!buffer) { fclose(file); return false; }
    size_t read = fread(buffer, 1, (size_t)size, file);
    fclose(file);
    if (read != (size_t)size) { free(buffer); return false; }
    buffer[size] = '\0';
    *out_text = buffer;
    return true;
}

static bool parse_uint32(const char *text, uint32_t *out)
{
    if (!text || !*text) return false;
    char *end = NULL;
    unsigned long value = strtoul(text, &end, 10);
    if (!end || *end != '\0' || value > 0xFFFFFFFFul) return false;
    *out = (uint32_t)value;
    return true;
}

static bool percent_encode(const char *input, char **out)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t len = strlen(input);
    if (len > (SIZE_MAX - 1u) / 3u) return false;
    char *encoded = (char *)malloc(len * 3u + 1u);
    if (!encoded) return false;
    size_t pos = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)input[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~') {
            encoded[pos++] = (char)c;
        } else {
            encoded[pos++] = '%';
            encoded[pos++] = hex[c >> 4];
            encoded[pos++] = hex[c & 0x0Fu];
        }
    }
    encoded[pos] = '\0';
    *out = encoded;
    return true;
}

static char *build_qr_link(const char *base, const char *payload)
{
    char *encoded = NULL;
    if (!percent_encode(payload, &encoded)) return NULL;
    size_t base_len = strlen(base);
    size_t encoded_len = strlen(encoded);
    bool has_query = strchr(base, '?') != NULL;
    char sep = has_query ? '&' : '?';
    if (base_len > 0u && (base[base_len - 1u] == '?' || base[base_len - 1u] == '&')) {
        sep = '\0';
    }
    size_t need = base_len + (sep != '\0' ? 1u : 0u) + 5u + encoded_len + 1u;
    char *link = (char *)malloc(need);
    if (!link) {
        free(encoded);
        return NULL;
    }
    size_t pos = 0;
    memcpy(link + pos, base, base_len);
    pos += base_len;
    if (sep != '\0') link[pos++] = sep;
    memcpy(link + pos, "data=", 5u);
    pos += 5u;
    memcpy(link + pos, encoded, encoded_len + 1u);
    free(encoded);
    return link;
}

static bool stdout_supports_hyperlink(void)
{
#if defined(_WIN32)
    return false;
#else
    if (isatty(STDOUT_FILENO) == 0) return false;
    const char *term = getenv("TERM");
    return !term || strcmp(term, "dumb") != 0;
#endif
}

static void print_qr_link(const char *link)
{
    if (stdout_supports_hyperlink()) {
        printf("\x1b]8;;%s\x07%s\x1b]8;;\x07\n", link, link);
    } else {
        printf("%s\n", link);
    }
}

int gb_sample_run(const gb_sample_device *device, int argc, char **argv)
{
    if (!device || !device->title || !device->factory) return 2;

    uint16_t port = 0;
    const char *host = NULL;
    const char *passcode = NULL;
    const char *did_hex = NULL;
    const char *credentials_path = NULL;
    const char *qr_page_url = GB_SAMPLE_QR_PAGE_URL;
    bool open_window = true;
    uint32_t window_seconds = 600;
    bool use_mdns = true;
    bool timed_validation = true;
    bool auto_report = true;
    bool verbose = false;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(arg, "--port") == 0 && i + 1 < argc) {
            uint32_t value = 0;
            if (!parse_uint32(argv[++i], &value) || value > 65535) {
                fprintf(stderr, "invalid --port value\n");
                return 2;
            }
            port = (uint16_t)value;
        } else if (strcmp(arg, "--host") == 0 && i + 1 < argc) {
            host = argv[++i];
        } else if (strcmp(arg, "--passcode") == 0 && i + 1 < argc) {
            passcode = argv[++i];
        } else if (strcmp(arg, "--did") == 0 && i + 1 < argc) {
            did_hex = argv[++i];
        } else if (strcmp(arg, "--credentials") == 0 && i + 1 < argc) {
            credentials_path = argv[++i];
        } else if (strcmp(arg, "--qr-url") == 0 && i + 1 < argc) {
            qr_page_url = argv[++i];
            if (qr_page_url[0] == '\0') {
                fprintf(stderr, "invalid --qr-url value\n");
                return 2;
            }
        } else if (strcmp(arg, "--no-window") == 0) {
            open_window = false;
        } else if (strcmp(arg, "--window") == 0 && i + 1 < argc) {
            if (!parse_uint32(argv[++i], &window_seconds)) {
                fprintf(stderr, "invalid --window value\n");
                return 2;
            }
        } else if (strcmp(arg, "--no-mdns") == 0) {
            use_mdns = false;
        } else if (strcmp(arg, "--no-timed") == 0) {
            timed_validation = false;
        } else if (strcmp(arg, "--no-auto-report") == 0) {
            auto_report = false;
        } else if (strcmp(arg, "--verbose") == 0) {
            verbose = true;
        } else {
            fprintf(stderr, "unknown option: %s\n", arg);
            print_usage(argv[0]);
            return 2;
        }
    }

    sample_runtime rt;
    memset(&rt, 0, sizeof(rt));
    rt.device = device;
    rt.show_debug = verbose;

    GbProduct *probe = device->factory("0000000000000000000000");
    if (!probe) {
        fprintf(stderr, "failed to create generated product\n");
        return 1;
    }
    gb_server_config config;
    gb_server_config_init_from_product(&config, probe, device->title);
    GbProduct_Delete(probe);
    config.port = port;
    config.association_window_initially_open = open_window;
    config.association_window_duration_sec = window_seconds;
    config.supports_timed_validation = timed_validation;
    config.auto_report_changes = auto_report;

    if (passcode) {
        if (!gb_passcode_is_valid(passcode)) {
            fprintf(stderr, "invalid passcode: %s (need 11 digits with valid check digit)\n", passcode);
            return 2;
        }
        snprintf(config.static_passcode, sizeof(config.static_passcode), "%s", passcode);
    }
    if (did_hex) {
        uint8_t did[16];
        size_t did_len = 0;
        if (!gb_hex_decode(did_hex, did, &did_len) || did_len != 11) {
            fprintf(stderr, "invalid --did: expected 22 hex digits\n");
            return 2;
        }
        memcpy(config.did, did, 11);
    }
    if (credentials_path) {
        char *json = NULL;
        if (!read_file(credentials_path, &json)) {
            fprintf(stderr, "failed to read credentials: %s\n", credentials_path);
            return 2;
        }
        bool ok = gb_credentials_from_json_text(json, &rt.credentials);
        free(json);
        if (!ok) {
            fprintf(stderr, "failed to parse credentials JSON: %s\n", credentials_path);
            return 2;
        }
        rt.has_credentials = true;
        config.credentials = &rt.credentials;
    }

    char error[128];
    rt.udp = gb_udp_open(port, false, error, sizeof(error));
    if (!rt.udp) {
        fprintf(stderr, "failed to open UDP port %u: %s\n", (unsigned)port, error);
        if (rt.has_credentials) gb_credentials_free(&rt.credentials);
        return 1;
    }
    uint16_t bound_port = gb_udp_local_port(rt.udp);
    config.port = bound_port;

    gb_device *dev = gb_device_create(&config, device->factory,
                                      &rt, sample_send);
    if (!dev) {
        fprintf(stderr, "failed to create generated device\n");
        gb_udp_close(rt.udp);
        if (rt.has_credentials) gb_credentials_free(&rt.credentials);
        return 1;
    }
    gb_server *server = gb_device_server(dev);
    if (!server) {
        fprintf(stderr, "failed to access gb server\n");
        gb_device_destroy(dev);
        gb_udp_close(rt.udp);
        if (rt.has_credentials) gb_credentials_free(&rt.credentials);
        return 1;
    }
    gb_server_set_log_callback(server, sample_log, &rt);
    gb_server_set_state_callback(server, sample_state, &rt);
    if (device->setup) device->setup(dev, device->user);
    (void)gb_device_sync_properties(dev);

    char local_host[64];
    if (!host || !*host) {
        if (!gb_udp_local_ipv4(local_host, sizeof(local_host))) {
            snprintf(local_host, sizeof(local_host), "127.0.0.1");
        }
        host = local_host;
    }

    char did_text[24];
    gb_hex_encode(config.did, 11, did_text, false);

    if (use_mdns) {
        memset(rt.mdns_ipv4, 0, sizeof(rt.mdns_ipv4));
        (void)parse_ipv4(host, rt.mdns_ipv4);
        char mdns_error[128];
        rt.mdns = gb_mdns_service_open(mdns_error, sizeof(mdns_error));
        if (!rt.mdns) {
            fprintf(stderr, "warning: mDNS advertisement disabled: %s\n", mdns_error);
        } else {
            rt.mdns_dirty = true;
            sample_mdns_refresh(&rt, server, bound_port);
        }
    }

    char advertise_text[160];
    if (!rt.mdns) {
        snprintf(advertise_text, sizeof(advertise_text), "%s",
                 use_mdns ? "(unavailable)" : "disabled (--no-mdns)");
    } else if (rt.mdns_kind == GB_MDNS_KIND_UNASSOCIATED) {
        snprintf(advertise_text, sizeof(advertise_text), "%s (%s.%s.local)",
                 GB_MDNS_SERVICE_UNASSOCIATED, did_text,
                 GB_MDNS_SERVICE_UNASSOCIATED);
    } else if (rt.mdns_kind == GB_MDNS_KIND_ASSOCIATED) {
        snprintf(advertise_text, sizeof(advertise_text), "%s (%s.%s.local)",
                 GB_MDNS_SERVICE_ASSOCIATED, did_text,
                 GB_MDNS_SERVICE_ASSOCIATED);
    } else {
        snprintf(advertise_text, sizeof(advertise_text), "(none)");
    }

    char passcode_text[14] = "-----------";
    if (config.static_passcode[0]) gb_passcode_format(config.static_passcode, passcode_text);
    char qr[512];
    qr[0] = '\0';
    (void)gb_server_encode_qr(server, host, bound_port, qr, sizeof(qr));
    char *qr_link = NULL;
    if (qr[0]) {
        qr_link = build_qr_link(qr_page_url, qr);
        if (!qr_link) fprintf(stderr, "failed to build QR link\n");
    }
    gb_server_snapshot snap;
    gb_server_snapshot_get(server, gb_platform_monotonic_ms(), &snap);

    GbProduct *product = gb_device_product(dev);
    const char *type_urn = product && product->type_urn ? product->type_urn : "-";
    printf("============================================================\n");
    printf("%s\n", device->title);
    printf("  model      : %s\n", type_urn);
    printf("  DID        : %s\n", did_text);
    printf("  endpoint   : %s:%u (udp)\n", host, (unsigned)bound_port);
    printf("  passcode   : %s\n", passcode_text);
    printf("  window     : %s (%.0f s)\n", snap.window_open ? "open" : "closed",
           (double)window_seconds);
    printf("  advertise  : %s\n", advertise_text);
    printf("  credentials: %s\n", rt.has_credentials ? "loaded" : "none (attestation disabled)");
    printf("  QR payload : %s\n", qr[0] ? qr : "(not available)");
    printf("  QR link    : ");
    if (qr_link) {
        print_qr_link(qr_link);
    } else {
        printf("(not available)\n");
    }
    free(qr_link);
    if (strcmp(host, "127.0.0.1") == 0) {
        printf("  note       : endpoint is loopback; use --host so other devices can connect\n");
    }
    printf("  logs       : verbose=%s\n", verbose ? "on" : "off (--verbose)");
    printf("============================================================\n");
    fflush(stdout);

    g_stop_requested = 0;
    void (*prev_int)(int) = signal(SIGINT, handle_signal);
    void (*prev_term)(int) = signal(SIGTERM, handle_signal);

    uint8_t *buffer = (uint8_t *)malloc(65536);
    int exit_code = 0;
    if (!buffer) {
        fprintf(stderr, "out of memory\n");
        exit_code = 1;
    } else {
        uint64_t last_print = gb_platform_monotonic_ms();
        while (!g_stop_requested) {
            gb_peer from;
            int received = gb_udp_receive(rt.udp, &from, buffer, 65536, 10);
            uint64_t now = gb_platform_monotonic_ms();
            if (received > 0) {
                gb_server_handle_datagram(server, &from, buffer, (size_t)received);
            }
            now = gb_platform_monotonic_ms();
            gb_server_tick(server, now);
            if (device->tick) device->tick(dev, device->user, now);
            if (rt.mdns) {
                sample_mdns_refresh(&rt, server, bound_port);
                gb_mdns_service_poll(rt.mdns, now);
            }
            if (verbose && now - last_print >= 5000) {
                last_print = now;
                gb_server_snapshot_get(server, now, &snap);
                printf("-- status: window=%s acl=%u sessions=%u time_synced=%s --\n",
                       snap.window_open ? "open" : "closed", (unsigned)snap.acl_count,
                       (unsigned)snap.session_count, snap.time_synced ? "yes" : "no");
                fflush(stdout);
            }
        }
        free(buffer);
    }

    signal(SIGINT, prev_int ? prev_int : SIG_DFL);
    signal(SIGTERM, prev_term ? prev_term : SIG_DFL);
    if (rt.mdns) {
        gb_mdns_service_close(rt.mdns);
        rt.mdns = NULL;
    }
    gb_device_destroy(dev);
    gb_udp_close(rt.udp);
    if (rt.has_credentials) gb_credentials_free(&rt.credentials);
    printf("stopped.\n");
    return exit_code;
}
