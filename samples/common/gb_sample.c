#include "gb_sample.h"

#include "gbcore/gb_crypto.h"
#include "gbcore/gb_platform.h"
#include "gbcore/gb_udp.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile sig_atomic_t g_stop_requested = 0;

static void handle_signal(int sig)
{
    (void)sig;
    g_stop_requested = 1;
}

typedef struct sample_runtime {
    const gb_sample_device *device;
    gb_udp_socket *udp;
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
    (void)rt;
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
           "  --no-window         start with the association window closed\n"
           "  --window SECONDS    association window duration (default 600)\n"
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

int gb_sample_run(const gb_sample_device *device, int argc, char **argv)
{
    if (!device || !device->model || !device->title || !device->factory) return 2;

    uint16_t port = 0;
    const char *host = NULL;
    const char *passcode = NULL;
    const char *did_hex = NULL;
    const char *credentials_path = NULL;
    bool open_window = true;
    uint32_t window_seconds = 600;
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
        } else if (strcmp(arg, "--no-window") == 0) {
            open_window = false;
        } else if (strcmp(arg, "--window") == 0 && i + 1 < argc) {
            if (!parse_uint32(argv[++i], &window_seconds)) {
                fprintf(stderr, "invalid --window value\n");
                return 2;
            }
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

    gb_server_config config;
    gb_server_config_init_from_model(&config, device->model, device->title);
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

    gb_server *server = gb_server_create(&config, device->model, &rt, sample_send);
    if (!server) {
        fprintf(stderr, "failed to create gb server\n");
        gb_udp_close(rt.udp);
        if (rt.has_credentials) gb_credentials_free(&rt.credentials);
        return 1;
    }
    gb_server_set_log_callback(server, sample_log, &rt);
    gb_server_set_state_callback(server, sample_state, &rt);
    gb_bridge *bridge = gb_bridge_create(server, device->factory);
    if (!bridge) {
        fprintf(stderr, "failed to create device bridge\n");
        gb_server_destroy(server);
        gb_udp_close(rt.udp);
        if (rt.has_credentials) gb_credentials_free(&rt.credentials);
        return 1;
    }
    if (device->setup) device->setup(bridge, device->user);
    (void)gb_bridge_sync_properties(bridge);

    char local_host[64];
    if (!host || !*host) {
        if (!gb_udp_local_ipv4(local_host, sizeof(local_host))) {
            snprintf(local_host, sizeof(local_host), "127.0.0.1");
        }
        host = local_host;
    }

    char did_text[24];
    gb_hex_encode(config.did, 11, did_text, false);
    char passcode_text[14] = "-----------";
    if (config.static_passcode[0]) gb_passcode_format(config.static_passcode, passcode_text);
    char qr[512];
    qr[0] = '\0';
    (void)gb_server_encode_qr(server, host, bound_port, qr, sizeof(qr));
    gb_server_snapshot snap;
    gb_server_snapshot_get(server, gb_platform_monotonic_ms(), &snap);

    printf("============================================================\n");
    printf("%s\n", device->title);
    printf("  model      : %s\n", device->model->type_urn ? device->model->type_urn : "-");
    printf("  DID        : %s\n", did_text);
    printf("  endpoint   : %s:%u (udp)\n", host, (unsigned)bound_port);
    printf("  passcode   : %s\n", passcode_text);
    printf("  window     : %s (%.0f s)\n", snap.window_open ? "open" : "closed",
           (double)window_seconds);
    printf("  credentials: %s\n", rt.has_credentials ? "loaded" : "none (attestation disabled)");
    printf("  QR payload : %s\n", qr[0] ? qr : "(not available)");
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
            if (device->tick) device->tick(bridge, device->user, now);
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
    gb_bridge_destroy(bridge);
    gb_server_destroy(server);
    gb_udp_close(rt.udp);
    if (rt.has_credentials) gb_credentials_free(&rt.credentials);
    printf("stopped.\n");
    return exit_code;
}
