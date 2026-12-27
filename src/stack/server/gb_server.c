#include "gb_server_internal.h"

#include "gbcore/stack/platform/gb_platform.h"
#include "gbcore/stack/qr/gb_qr.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GB_SESSION_MAX_LIFETIME_MS (7u * 24u * 60u * 60u * 1000u)
#define GB_SESSION_NEGOTIATION_TIMEOUT_MS 5000u
#define GB_PAKE_PHASE_TIMEOUT_MS 30000u
#define GB_DEFAULT_MAX_MODEL_SIZE (512u * 1024u)

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */
static void copy_string(char *dst, size_t cap, const char *src)
{
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t len = strlen(src);
    if (len >= cap) len = cap - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static bool is_hex_digit(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static uint8_t hex_value(char c)
{
    if (c >= '0' && c <= '9') return (uint8_t)(c - '0');
    if (c >= 'a' && c <= 'f') return (uint8_t)(c - 'a' + 10);
    return (uint8_t)(c - 'A' + 10);
}

void gb_server_generate_passcode(char out[12])
{
    if (!out) return;
    for (int attempt = 0; attempt < 4096; attempt++) {
        char first10[11];
        for (int i = 0; i < 10; i++) {
            uint8_t byte = 0;
            gb_platform_random(&byte, 1);
            first10[i] = (char)('0' + (byte % 10));
        }
        first10[10] = '\0';
        int check = gb_passcode_check_digit(first10);
        if (check >= 0) {
            memcpy(out, first10, 10);
            out[10] = (char)('0' + check);
            out[11] = '\0';
            return;
        }
    }
    /* Deterministic valid fallback: 1234567890 is rejected (consecutive),
     * 1357924680 has a valid check digit computed below. */
    char fallback[11] = "1357924680";
    int check = gb_passcode_check_digit(fallback);
    memcpy(out, fallback, 10);
    out[10] = (char)('0' + (check >= 0 ? check : 0));
    out[11] = '\0';
}

void gb_server_config_init(gb_server_config *config)
{
    if (!config) return;
    memset(config, 0, sizeof(*config));
    copy_string(config->name, sizeof(config->name), "GB Device");
    gb_platform_random(config->did, 11);
    copy_string(config->category_id, sizeof(config->category_id), "00");
    config->category_code[0] = 0x00;
    config->category_code[1] = '0';
    config->category_code[2] = '0';
    copy_string(config->brand_id, sizeof(config->brand_id), "0");
    copy_string(config->description_code, sizeof(config->description_code), "000");
    gb_default_model_id_for_category("00", config->model_id);
    config->model_id_len = 11;
    copy_string(config->product_info_query_id, sizeof(config->product_info_query_id), "1000");
    config->heartbeat_period = 30;
    config->model_storage_type = 0;
    config->feature = 0;
    config->capability = GB_CAP_SIMULATOR_DEFAULT;
    config->associated_capability = 0x03;
    config->port = 0;
    config->broadcast_version = 0;
    config->extend_data[0] = '\0';
    gb_server_generate_passcode(config->static_passcode);
    config->dynamic_passcode[0] = '\0';
    config->has_dynamic_passcode = false;
    gb_platform_random(config->pake_salt, 16);
    config->pake_salt_len = 16;
    config->pake_iterations = 1000;
    config->max_acl_records = 16;
    config->association_window_initially_open = true;
    config->association_window_duration_sec = 600;
    config->max_failed_attempts = 0;
    config->auto_report_changes = true;
    config->heartbeat_enabled = true;
    config->supports_timed_validation = true;
    config->netconfig_status_report = false;
    config->max_model_size = GB_DEFAULT_MAX_MODEL_SIZE;
    config->credentials = NULL;
    config->type_urn[0] = '\0';
}

void gb_server_config_init_from_product(gb_server_config *config,
                                        const GbProduct *product,
                                        const char *name)
{
    if (!config) return;
    gb_server_config_init(config);
    if (name && *name) copy_string(config->name, sizeof(config->name), name);
    if (!product || !product->type_urn) return;
    copy_string(config->type_urn, sizeof(config->type_urn), product->type_urn);
    gb_device_type_info info;
    if (gb_device_type_parse(product->type_urn, &info)) {
        copy_string(config->category_id, sizeof(config->category_id), info.category_id);
        size_t code_len = strlen(info.code_hex);
        if (code_len >= 6) {
            const char *suffix = info.code_hex + code_len - 6;
            bool ok = true;
            for (int i = 0; i < 6; i++)
                if (!is_hex_digit(suffix[i])) ok = false;
            if (ok) {
                for (int i = 0; i < 3; i++)
                    config->category_code[i] = (uint8_t)((hex_value(suffix[i * 2]) << 4) |
                                                         hex_value(suffix[i * 2 + 1]));
            }
        }
        gb_device_type_model_id(&info, config->model_id);
        config->model_id_len = 11;
    }
}

/* ------------------------------------------------------------------ */
/* Logging / state / time                                              */
/* ------------------------------------------------------------------ */
void gb_peer_format(const gb_peer *peer, char *out, size_t out_cap)
{
    if (!out || out_cap == 0) return;
    if (!peer) { out[0] = '\0'; return; }
    if (peer->bearer == GB_PEER_BEARER_BLE) {
        snprintf(out, out_cap, "BLE#%u", (unsigned)peer->handle);
        return;
    }
    if (!peer->is_ipv6) {
        snprintf(out, out_cap, "%u.%u.%u.%u:%u", peer->address[0], peer->address[1],
                 peer->address[2], peer->address[3], (unsigned)peer->port);
    } else {
        char addr[64];
        size_t o = 0;
        for (int i = 0; i < 8 && o + 5 < sizeof(addr); i++) {
            int n = snprintf(addr + o, sizeof(addr) - o, "%s%02x%02x",
                             i == 0 ? "" : ":", peer->address[i * 2], peer->address[i * 2 + 1]);
            if (n > 0) o += (size_t)n;
        }
        addr[o < sizeof(addr) ? o : sizeof(addr) - 1] = '\0';
        snprintf(out, out_cap, "[%s]:%u", addr, (unsigned)peer->port);
    }
}

bool gb_peer_equal(const gb_peer *a, const gb_peer *b)
{
    if (!a || !b) return false;
    if (a->bearer != b->bearer) return false;
    if (a->bearer == GB_PEER_BEARER_BLE) return a->handle == b->handle;
    if (a->is_ipv6 != b->is_ipv6 || a->port != b->port) return false;
    return memcmp(a->address, b->address, sizeof(a->address)) == 0;
}

void gb_peer_set_ble(gb_peer *peer, uint16_t conn_handle)
{
    if (!peer) return;
    memset(peer, 0, sizeof(*peer));
    peer->bearer = GB_PEER_BEARER_BLE;
    peer->handle = conn_handle;
}

void gb_server_log(gb_server *server, gb_log_level level, const char *category,
                   const char *title, const char *detail, const gb_peer *peer)
{
    if (!server || !server->log_fn) return;
    char peer_text[96];
    peer_text[0] = '\0';
    if (peer) gb_peer_format(peer, peer_text, sizeof(peer_text));
    server->log_fn(server->log_user, level, category ? category : "",
                   title ? title : "", detail ? detail : "",
                   peer ? peer_text : NULL);
}

void gb_server_notify_state(gb_server *server)
{
    if (server && server->state_fn) server->state_fn(server->state_user);
}

bool gb_server_current_utc(const gb_server *server, uint64_t now_ms, uint32_t *out)
{
    if (!server || !server->time_synced) return false;
    uint64_t delta_ms = now_ms > server->sync_uptime_ms ? now_ms - server->sync_uptime_ms : 0;
    uint64_t elapsed = delta_ms / 1000u;
    if (elapsed > UINT32_MAX) elapsed = UINT32_MAX;
    uint32_t value = server->synced_utc + (uint32_t)elapsed;
    if (out) *out = value;
    return true;
}

bool gb_server_sync_utc(gb_server *server, uint32_t utc, uint64_t now_ms)
{
    if (!server) return false;
    if (!server->time_synced) {
        server->time_synced = true;
        server->synced_utc = utc;
        server->sync_uptime_ms = now_ms;
        char detail[32];
        snprintf(detail, sizeof(detail), "%u", (unsigned)utc);
        gb_server_log(server, GB_LOG_INFO, "时间", "已同步 UTC 时间", detail, NULL);
        return true;
    }
    uint32_t current = 0;
    (void)gb_server_current_utc(server, now_ms, &current);
    if (utc > current) {
        server->synced_utc = utc;
        server->sync_uptime_ms = now_ms;
        char detail[64];
        snprintf(detail, sizeof(detail), "%u -> %u", (unsigned)current, (unsigned)utc);
        gb_server_log(server, GB_LOG_INFO, "时间", "UTC 时间向前同步", detail, NULL);
        return true;
    }
    return false;
}

void gb_server_persist_acl(gb_server *server)
{
    if (!server) return;
    if (server->acl_fn) server->acl_fn(server->acl_user, server->acl, server->acl_count);
}

/* ------------------------------------------------------------------ */
/* Model helpers                                                       */
/* ------------------------------------------------------------------ */
bool gb_server_encode_value_wire(const gb_runtime_property *def,
                                 const gb_value *value, gb_buf *out)
{
    if (!def || !value || !out) return false;
    int decimals = gb_runtime_scale_decimals(def);
    if (decimals < 0) decimals = 0;
    if (decimals > 127) decimals = 127;
    return gb_value_encode_wire(value, def->format, (int8_t)decimals, out);
}

bool gb_server_encode_business_tlv(gb_buf *out, uint16_t tag,
                                   const uint8_t *value, size_t value_len)
{
    if (value_len > 0xFFFFu) return false;
    uint8_t header[2];
    header[0] = (uint8_t)(tag >> 8);
    header[1] = (uint8_t)(tag & 0xFFu);
    uint8_t length[3];
    size_t length_len = 0;
    if (!gb_var_length_encode((uint16_t)value_len, length, &length_len)) return false;
    return gb_buf_append(out, header, 2) &&
           gb_buf_append(out, length, length_len) &&
           gb_buf_append(out, value, value_len);
}

bool gb_server_encode_failure_tlv(gb_buf *out, uint16_t tag, uint16_t feedback)
{
    uint8_t bytes[5];
    bytes[0] = (uint8_t)(tag >> 8);
    bytes[1] = (uint8_t)(tag & 0xFFu);
    bytes[2] = 0x00;
    bytes[3] = (uint8_t)(feedback & 0xFFu);
    bytes[4] = (uint8_t)(feedback >> 8);
    return gb_buf_append(out, bytes, sizeof(bytes));
}

/* ------------------------------------------------------------------ */
/* Transport plumbing                                                  */
/* ------------------------------------------------------------------ */
static gb_server *server_from_ctx(gb_peer_context *ctx);
static void handle_session_message(gb_server *server, gb_peer *peer,
                                   const uint8_t *message, size_t length);

static void peer_send_cb(void *user, const uint8_t *data, size_t length)
{
    gb_peer_context *ctx = (gb_peer_context *)user;
    gb_server *server = server_from_ctx(ctx);
    if (!server || server->shutting_down || !server->send) return;
    server->send(server->user, &ctx->peer, data, length);
}

static void peer_message_cb(void *user, const uint8_t *data, size_t length)
{
    gb_peer_context *ctx = (gb_peer_context *)user;
    gb_server *server = server_from_ctx(ctx);
    if (!server) return;
    handle_session_message(server, &ctx->peer, data, length);
}

static void peer_event_cb(void *user, gb_transport_event_type event,
                          uint8_t result_code, const char *detail)
{
    gb_peer_context *ctx = (gb_peer_context *)user;
    gb_server *server = server_from_ctx(ctx);
    if (!server) return;
    if (event == GB_TRANSPORT_EVENT_SYNC_COMPLETED) {
        gb_server_log(server, GB_LOG_INFO, "传输", "参数同步完成", "", &ctx->peer);
        gb_server_notify_state(server);
    } else if (event == GB_TRANSPORT_EVENT_RESULT) {
        char code[32];
        snprintf(code, sizeof(code), "%u", (unsigned)result_code);
        gb_server_log(server, result_code == GB_TRANSPORT_RESULT_RETRY_EXCEEDED
                                  ? GB_LOG_WARNING : GB_LOG_DEBUG,
                      "传输", "传输通知", detail ? detail : code, &ctx->peer);
    } else if (event == GB_TRANSPORT_EVENT_REASSEMBLY_TIMEOUT) {
        gb_server_log(server, GB_LOG_WARNING, "传输", "分片重组超时", "", &ctx->peer);
    }
}

/* Peer contexts are embedded in the server, so this is a simple reverse
 * lookup used by transport callbacks (bounded, only on callback entry). */
static gb_server *g_active_servers[16];
static size_t g_active_server_count;

static void register_server(gb_server *server)
{
    if (g_active_server_count < 16) g_active_servers[g_active_server_count++] = server;
}

static void unregister_server(gb_server *server)
{
    for (size_t i = 0; i < g_active_server_count; i++) {
        if (g_active_servers[i] == server) {
            g_active_servers[i] = g_active_servers[g_active_server_count - 1];
            g_active_server_count--;
            return;
        }
    }
}

static gb_server *server_from_ctx(gb_peer_context *ctx)
{
    for (size_t i = 0; i < g_active_server_count; i++) {
        gb_server *s = g_active_servers[i];
        uintptr_t start = (uintptr_t)&s->peers[0];
        uintptr_t end = (uintptr_t)&s->peers[GB_SERVER_MAX_PEERS];
        uintptr_t p = (uintptr_t)ctx;
        if (p >= start && p < end) return s;
    }
    return NULL;
}

gb_peer_context *gb_server_peer_context(gb_server *server, const gb_peer *peer)
{
    for (size_t i = 0; i < GB_SERVER_MAX_PEERS; i++) {
        if (server->peers[i].in_use && gb_peer_equal(&server->peers[i].peer, peer))
            return &server->peers[i];
    }
    for (size_t i = 0; i < GB_SERVER_MAX_PEERS; i++) {
        if (server->peers[i].in_use) continue;
        gb_peer_context *ctx = &server->peers[i];
        memset(ctx, 0, sizeof(*ctx));
        ctx->in_use = true;
        ctx->peer = *peer;
        gb_reliable_config config;
        gb_reliable_config_default(&config);
        if (!gb_reliable_init(&ctx->transport, &config, ctx, peer_send_cb,
                              peer_message_cb, peer_event_cb)) {
            ctx->in_use = false;
            return NULL;
        }
        return ctx;
    }
    gb_server_log(server, GB_LOG_ERROR, "传输", "对端上下文已满", "", peer);
    return NULL;
}

static void release_peer_context(gb_peer_context *ctx)
{
    if (!ctx || !ctx->in_use) return;
    gb_reliable_free(&ctx->transport);
    free(ctx->model_sent_offsets);
    memset(ctx, 0, sizeof(*ctx));
}

static bool send_transport_message(gb_server *server, const gb_peer *peer,
                                   const uint8_t *message, size_t length,
                                   bool unreliable_only)
{
    gb_peer_context *ctx = gb_server_peer_context(server, peer);
    if (!ctx) return false;
    uint64_t now = gb_platform_monotonic_ms();
    if (!unreliable_only && ctx->transport.is_synced) {
        int result = gb_reliable_send(&ctx->transport, message, length, now);
        if (result != 0) {
            char detail[64];
            snprintf(detail, sizeof(detail), "result %d length %u", result, (unsigned)length);
            gb_server_log(server, GB_LOG_ERROR, "传输", "可靠发送失败", detail, peer);
            return false;
        }
        return true;
    }
    int result = gb_reliable_send_unreliable(&ctx->transport, message, length);
    if (result != 0) {
        char detail[64];
        snprintf(detail, sizeof(detail), "length %u result %d", (unsigned)length, result);
        gb_server_log(server, result == 2 && !unreliable_only ? GB_LOG_WARNING : GB_LOG_ERROR,
                      "传输", !unreliable_only && !ctx->transport.is_synced
                                   ? "传输未同步，无法发送消息" : "非可靠发送失败",
                      detail, peer);
        return false;
    }
    return true;
}

bool gb_server_send_plain(gb_server *server, const gb_peer *to,
                          const gb_did_context *did_context,
                          const uint8_t *payload, size_t payload_len)
{
    uint8_t flag = 0;
    if (did_context && did_context->has_src) flag |= GB_SESSION_FLAG_HAS_SRC_DID;
    if (did_context && did_context->has_dst) flag |= GB_SESSION_FLAG_HAS_DST_DID;
    gb_buf wire;
    gb_buf_init(&wire);
    bool ok = gb_session_encode_plain(flag,
                                      did_context && did_context->has_src ? server->config.did : NULL,
                                      did_context && did_context->has_dst ? did_context->dst : NULL,
                                      payload, payload_len, &wire);
    if (!ok) {
        gb_server_log(server, GB_LOG_ERROR, "会话", "明文帧编码失败", "", to);
        gb_buf_free(&wire);
        return false;
    }
    ok = send_transport_message(server, to, wire.data, wire.len, false);
    gb_buf_free(&wire);
    return ok;
}

void gb_server_remove_session(gb_server *server, gb_session_state *session,
                              const char *reason)
{
    if (!server || !session || !session->active) return;
    uint16_t id = session->local_session_id;
    gb_peer peer = session->peer;
    session->closed = true;
    memset(session->cipher.session_key, 0, sizeof(session->cipher.session_key));
    memset(session->cipher.obfuscation_key, 0, sizeof(session->cipher.obfuscation_key));
    session->active = false;
    char detail[96];
    snprintf(detail, sizeof(detail), "SessionID %u, %s", (unsigned)id,
             reason ? reason : "");
    gb_server_log(server, GB_LOG_INFO, "会话", "会话已清除", detail, &peer);
    gb_server_notify_state(server);
}

void gb_server_remove_pending_session(gb_server *server, const char *reason)
{
    if (!server || !server->pending_session.active) return;
    gb_pending_session pending = server->pending_session;
    memset(&server->pending_session, 0, sizeof(server->pending_session));
    char detail[96];
    snprintf(detail, sizeof(detail), "SessionID %u, %s",
             (unsigned)pending.local_session_id, reason ? reason : "");
    gb_server_log(server, GB_LOG_INFO, "会话", "清除半开会话", detail, &pending.peer);
}

bool gb_server_send_encrypted(gb_server *server, gb_session_state *session,
                              const uint8_t *payload, size_t payload_len,
                              bool unreliable_only)
{
    if (!server || !session || !session->active || session->closed) return false;
    bool still_registered = false;
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++)
        if (&server->sessions[i] == session && session->active) still_registered = true;
    if (!still_registered) return false;
    uint32_t msg_id = session->tx_msg_id;
    if (msg_id == 0) return false;
    uint8_t flag = 0;
    if (session->outgoing_did.has_src) flag |= GB_SESSION_FLAG_HAS_SRC_DID;
    if (session->outgoing_did.has_dst) flag |= GB_SESSION_FLAG_HAS_DST_DID;
    gb_buf wire;
    gb_buf_init(&wire);
    bool ok = gb_session_seal(&session->cipher, payload, payload_len, msg_id, flag,
                              session->outgoing_did.has_src ? server->config.did : NULL,
                              session->outgoing_did.has_dst ? session->outgoing_did.dst : NULL,
                              &wire);
    if (!ok) {
        gb_server_log(server, GB_LOG_ERROR, "会话", "加密会话帧失败", "", &session->peer);
        gb_buf_free(&wire);
        return false;
    }
    bool sent = send_transport_message(server, &session->peer, wire.data, wire.len,
                                       unreliable_only);
    gb_buf_free(&wire);
    if (!sent) return false;
    session->last_activity_ms = gb_platform_monotonic_ms();
    if (msg_id == UINT32_MAX) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "发送 MsgID 即将耗尽，关闭会话", "", &session->peer);
        gb_server_remove_session(server, session, "MsgID 耗尽");
    } else {
        session->tx_msg_id = msg_id + 1;
    }
    return true;
}

bool gb_server_send_response(gb_server *server, uint8_t opcode,
                             const uint8_t *data, size_t data_len,
                             const gb_did_context *reply_did,
                             gb_peer *peer, gb_session_state *session)
{
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = gb_buf_append_byte(&payload, opcode) &&
              gb_buf_append(&payload, data, data_len);
    if (ok) {
        if (session) ok = gb_server_send_encrypted(server, session, payload.data, payload.len, false);
        else ok = gb_server_send_plain(server, peer, reply_did, payload.data, payload.len);
    }
    gb_buf_free(&payload);
    return ok;
}

static void send_assoc_error(gb_server *server, uint8_t opcode, uint8_t error,
                             const gb_did_context *reply_did,
                             gb_peer *peer, gb_session_state *session)
{
    (void)gb_server_send_response(server, opcode, &error, 1, reply_did, peer, session);
}

/* ------------------------------------------------------------------ */
/* Session message routing                                             */
/* ------------------------------------------------------------------ */
static void handle_business_payload(gb_server *server, const uint8_t *payload,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session)
{
    if (len < 1) return;
    uint8_t opcode = payload[0];
    const uint8_t *data = payload + 1;
    size_t data_len = len - 1;

    if (session) {
        switch (opcode) {
        case GB_OP_SESSION_CLOSE: {
            uint8_t reason = data_len > 0 ? data[0] : 0;
            char detail[64];
            snprintf(detail, sizeof(detail), "对端关闭会话，原因 %u", (unsigned)reason);
            gb_server_remove_session(server, session, detail);
            break;
        }
        case GB_OP_HEARTBEAT:
            gb_server_log(server, GB_LOG_DEBUG, "心跳", "收到心跳", "", peer);
            break;
        case GB_OP_ASSOC_QUERY_REQ:
            gb_server_handle_assoc_query(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_ASSOC_DELETE_REQ:
            gb_server_handle_assoc_delete(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_PRODUCT_INFO_REQ:
            gb_server_handle_product_info_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_LOCAL_MODEL_REQ:
            gb_server_handle_local_model_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_PROPERTY_READ_REQ:
            gb_server_handle_property_read(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_PROPERTY_WRITE_REQ:
            gb_server_handle_property_write(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_TIMED_PROPERTY_WRITE_REQ:
            gb_server_handle_timed_property_write(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_ACTION_INVOKE_REQ:
            gb_server_handle_action_invoke(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_TIMED_ACTION_INVOKE_REQ:
            gb_server_handle_timed_action_invoke(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_NETCONFIG_REQ:
            gb_server_handle_netconfig_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_NETCONFIG_RSP:
        case GB_OP_NETCONFIG_RESULT:
        case GB_OP_OTA_AVAILABLE_REQ:
        case GB_OP_OTA_PROGRESS_REPORT:
            gb_server_log(server, GB_LOG_DEBUG, "业务", "忽略设备侧响应操作码", "", peer);
            break;
        case GB_OP_OTA_AVAILABLE_RSP:
            gb_server_handle_ota_available_rsp(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_OTA_VERSION_REQ:
            gb_server_handle_ota_version_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_OTA_VERSION_RSP:
        case GB_OP_OTA_UPGRADE_RSP:
        case GB_OP_OTA_START_RSP:
        case GB_OP_OTA_TRANSFER_RSP:
        case GB_OP_OTA_STATUS_RSP:
            gb_server_log(server, GB_LOG_DEBUG, "OTA", "忽略设备侧 OTA 响应操作码", "", peer);
            break;
        case GB_OP_OTA_UPGRADE_REQ:
            gb_server_handle_ota_upgrade_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_OTA_START_REQ:
            gb_server_handle_ota_start_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_OTA_TRANSFER_REQ:
            gb_server_handle_ota_transfer_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_OTA_STATUS_REQ:
            gb_server_handle_ota_status_req(server, data, data_len, reply_did, peer, session);
            break;
        case GB_OP_SESSION_REQ:
        case GB_OP_SESSION_RSP:
        case GB_OP_SESSION_FINISH:
            gb_server_log(server, GB_LOG_WARNING, "会话", "加密会话内收到会话建立操作码，忽略", "", peer);
            break;
        case 0x11u: case 0x12u: case 0x13u: case 0x14u: case 0x15u:
        case 0x16u: case 0x17u: case 0x18u: case 0x19u: case 0x1Au:
            gb_server_log(server, GB_LOG_WARNING, "关联", "加密会话内收到配置关联操作码，忽略", "", peer);
            break;
        default: {
            uint8_t reply[2] = { GB_OP_UNSUPPORTED, opcode };
            (void)gb_server_send_response(server, GB_OP_UNSUPPORTED, &reply[1], 1,
                                          reply_did, peer, session);
            gb_server_log(server, GB_LOG_WARNING, "业务", "不支持的操作码", "", peer);
            break;
        }
        }
        return;
    }

    switch (opcode) {
    case GB_OP_PBKDF_PARAM_REQ:
        gb_server_handle_pbkdf_param_req(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_PAKE1:
        gb_server_handle_pake1(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_PAKE3:
        gb_server_handle_pake3(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_ATTEST_REQ:
        gb_server_handle_attest_req(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_PROVISION_CONFIG:
        gb_server_handle_provision_config(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_SESSION_REQ:
        gb_server_handle_session_req(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_SESSION_FINISH:
        gb_server_handle_session_finish(server, data, data_len, reply_did, peer);
        break;
    case GB_OP_PRODUCT_INFO_REQ:
        gb_server_handle_product_info_req(server, data, data_len, reply_did, peer, NULL);
        break;
    case GB_OP_LOCAL_MODEL_REQ:
        gb_server_handle_local_model_req(server, data, data_len, reply_did, peer, NULL);
        break;
    case GB_OP_ASSOC_QUERY_REQ:
    case GB_OP_ASSOC_DELETE_REQ:
    case GB_OP_PROPERTY_READ_REQ:
    case GB_OP_PROPERTY_WRITE_REQ:
    case GB_OP_TIMED_PROPERTY_WRITE_REQ:
    case GB_OP_ACTION_INVOKE_REQ:
    case GB_OP_TIMED_ACTION_INVOKE_REQ:
    case GB_OP_SESSION_CLOSE:
    case GB_OP_HEARTBEAT:
    case GB_OP_ASSOC_DELETE_NOTIFY:
    case GB_OP_NETCONFIG_REQ:
    case GB_OP_OTA_AVAILABLE_REQ: case GB_OP_OTA_AVAILABLE_RSP:
    case GB_OP_OTA_VERSION_REQ: case GB_OP_OTA_VERSION_RSP:
    case GB_OP_OTA_UPGRADE_REQ: case GB_OP_OTA_UPGRADE_RSP:
    case GB_OP_OTA_START_REQ: case GB_OP_OTA_START_RSP:
    case GB_OP_OTA_TRANSFER_REQ: case GB_OP_OTA_TRANSFER_RSP:
    case GB_OP_OTA_PROGRESS_REPORT: case GB_OP_OTA_STATUS_REQ:
    case GB_OP_OTA_STATUS_RSP:
        gb_server_log(server, GB_LOG_WARNING, "安全", "该操作码需要已建立的加密会话，忽略", "", peer);
        break;
    case 0x12u: case 0x14u: case 0x16u: case 0x18u: case 0x1Au:
    case 0x47u: case 0x22u: case 0x24u:
    case GB_OP_NETCONFIG_RSP: case GB_OP_NETCONFIG_RESULT:
        gb_server_log(server, GB_LOG_DEBUG, "安全", "忽略设备侧响应操作码", "", peer);
        break;
    case 0x59u: case 0x5Bu: case 0x5Eu: case 0x60u: case 0x61u:
        gb_server_log(server, GB_LOG_DEBUG, "业务", "忽略上报/响应操作码", "", peer);
        break;
    default: {
        uint8_t original = opcode;
        (void)gb_server_send_response(server, GB_OP_UNSUPPORTED, &original, 1,
                                      reply_did, peer, NULL);
        gb_server_log(server, GB_LOG_WARNING, "业务", "不支持的操作码", "", peer);
        break;
    }
    }
    (void)send_assoc_error;
}

static void handle_session_message(gb_server *server, gb_peer *peer,
                                   const uint8_t *message, size_t length)
{
    if (length < 1) return;
    if (message[0] & GB_SESSION_FLAG_ENCRYPTED) {
        gb_session_envelope envelope;
        if (!gb_session_parse_encrypted_envelope(message, length, &envelope)) {
            gb_server_log(server, GB_LOG_DEBUG, "会话", "丢弃非法加密会话帧", "", peer);
            return;
        }
        gb_session_state *session = NULL;
        for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
            gb_session_state *candidate = &server->sessions[i];
            if (candidate->active && !candidate->closed &&
                candidate->local_session_id == envelope.session_id &&
                gb_peer_equal(&candidate->peer, peer)) {
                session = candidate;
                break;
            }
        }
        if (!session) {
            gb_server_log(server, GB_LOG_DEBUG, "会话", "未知会话标识，丢弃", "", peer);
            return;
        }
        uint64_t now = gb_platform_monotonic_ms();
        if (now - session->created_ms >= GB_SESSION_MAX_LIFETIME_MS) {
            gb_server_log(server, GB_LOG_INFO, "会话", "会话超过最大生存期", "", peer);
            gb_server_remove_session(server, session, "超过最大生存期");
            return;
        }
        gb_session_frame frame;
        gb_session_open_result result = gb_session_open(&session->cipher, message, length, &frame);
        if (result != GB_SESSION_OPEN_OK) {
            gb_server_log(server, GB_LOG_DEBUG, "会话", "会话帧认证失败，丢弃", "", peer);
            return;
        }
        if (frame.msg_id <= session->rx_msg_id) {
            gb_server_log(server, GB_LOG_DEBUG, "会话", "丢弃重放或旧 MsgID", "", peer);
            gb_session_frame_free(&frame);
            return;
        }
        session->rx_msg_id = frame.msg_id;
        session->last_activity_ms = now;
        gb_did_context outgoing;
        memset(&outgoing, 0, sizeof(outgoing));
        outgoing.has_src = frame.has_dst_did;
        outgoing.has_dst = frame.has_src_did;
        if (outgoing.has_dst) memcpy(outgoing.dst, frame.src_did, GB_SESSION_DID_LENGTH);
        session->outgoing_did = outgoing;
        handle_business_payload(server, frame.payload.data, frame.payload.len,
                                &outgoing, peer, session);
        gb_session_frame_free(&frame);
    } else {
        gb_session_plain_frame frame;
        if (!gb_session_decode_plain(message, length, &frame)) {
            gb_server_log(server, GB_LOG_DEBUG, "会话", "丢弃非法明文会话帧", "", peer);
            return;
        }
        if (frame.flag & GB_SESSION_FLAG_GROUP) {
            gb_server_log(server, GB_LOG_WARNING, "会话", "暂不支持组播会话帧，丢弃", "", peer);
            gb_session_plain_frame_free(&frame);
            return;
        }
        gb_did_context outgoing;
        memset(&outgoing, 0, sizeof(outgoing));
        outgoing.has_src = frame.has_dst_did;
        outgoing.has_dst = frame.has_src_did;
        if (outgoing.has_dst) memcpy(outgoing.dst, frame.src_did, GB_SESSION_DID_LENGTH);
        handle_business_payload(server, frame.payload.data, frame.payload.len,
                                &outgoing, peer, NULL);
        gb_session_plain_frame_free(&frame);
    }
}

void gb_server_handle_datagram(gb_server *server, const gb_peer *from,
                               const uint8_t *data, size_t len)
{
    if (!server || !from || !data) return;
    gb_transport_frame frame;
    if (!gb_transport_frame_decode(data, len, &frame)) {
        gb_server_log(server, GB_LOG_DEBUG, "传输", "丢弃无法解析的传输帧", "", from);
        return;
    }
    gb_peer_context *ctx = gb_server_peer_context(server, from);
    if (ctx) gb_reliable_receive(&ctx->transport, &frame, gb_platform_monotonic_ms());
    gb_transport_frame_free(&frame);
}

static uint32_t ble_mss_for_att_mtu(uint16_t att_mtu)
{
    uint32_t mtu = att_mtu < 23u ? 23u : att_mtu;
    return mtu - 7u; /* Part 1 table 7-1-13: BLE MSS = ATT_MTU - 7 */
}

void gb_server_handle_ble_frame(gb_server *server, uint16_t conn_handle,
                                uint16_t att_mtu, const uint8_t *data,
                                size_t len)
{
    if (!server || !data || len == 0) return;
    gb_peer peer;
    gb_peer_set_ble(&peer, conn_handle);
    gb_transport_frame frame;
    if (!gb_transport_frame_decode(data, len, &frame)) {
        gb_server_log(server, GB_LOG_DEBUG, "传输", "丢弃无法解析的 BLE 传输帧", "", &peer);
        return;
    }
    gb_peer_context *ctx = gb_server_peer_context(server, &peer);
    if (ctx) {
        uint32_t mss = ble_mss_for_att_mtu(att_mtu);
        if (ctx->transport.config.mss != mss) {
            char detail[48];
            snprintf(detail, sizeof(detail), "ATT_MTU %u -> MSS %u",
                     (unsigned)(att_mtu < 23u ? 23u : att_mtu), (unsigned)mss);
            gb_server_log(server, GB_LOG_DEBUG, "传输", "更新 BLE 传输 MSS", detail, &peer);
            ctx->transport.config.mss = mss;
        }
        gb_reliable_receive(&ctx->transport, &frame, gb_platform_monotonic_ms());
    }
    gb_transport_frame_free(&frame);
}

void gb_server_ble_disconnected(gb_server *server, uint16_t conn_handle)
{
    if (!server) return;
    gb_peer peer;
    gb_peer_set_ble(&peer, conn_handle);
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        gb_session_state *session = &server->sessions[i];
        if (session->active && gb_peer_equal(&session->peer, &peer))
            gb_server_remove_session(server, session, "BLE 连接断开");
    }
    if (server->pending_session.active &&
        gb_peer_equal(&server->pending_session.peer, &peer))
        gb_server_remove_pending_session(server, "BLE 连接断开");
    if (server->association.active && gb_peer_equal(&server->association.peer, &peer)) {
        memset(&server->association, 0, sizeof(server->association));
        gb_server_log(server, GB_LOG_INFO, "关联", "BLE 连接断开，终止当前配置关联流程", "", &peer);
        gb_server_notify_state(server);
    }
    if (server->cached_attest.valid && gb_peer_equal(&server->cached_attest.peer, &peer))
        server->cached_attest.valid = false;
    if (server->cached_provision.valid && gb_peer_equal(&server->cached_provision.peer, &peer))
        server->cached_provision.valid = false;
    for (size_t i = 0; i < GB_SERVER_MAX_PEERS; i++) {
        if (server->peers[i].in_use && gb_peer_equal(&server->peers[i].peer, &peer)) {
            release_peer_context(&server->peers[i]);
            break;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Lifecycle                                                           */
/* ------------------------------------------------------------------ */
gb_server *gb_server_create(const gb_server_config *config,
                            const GbProduct *product,
                            void *user, gb_server_send_fn send)
{
    if (!config || !product || !send) return NULL;
    gb_server *server = (gb_server *)calloc(1, sizeof(*server));
    if (!server) return NULL;
    server->config = *config;
    server->config.category_id[sizeof(server->config.category_id) - 1] = '\0';
    server->config.brand_id[sizeof(server->config.brand_id) - 1] = '\0';
    server->config.description_code[sizeof(server->config.description_code) - 1] = '\0';
    server->config.static_passcode[sizeof(server->config.static_passcode) - 1] = '\0';
    server->config.dynamic_passcode[sizeof(server->config.dynamic_passcode) - 1] = '\0';
    server->config.name[sizeof(server->config.name) - 1] = '\0';
    server->config.product_info_query_id[sizeof(server->config.product_info_query_id) - 1] = '\0';
    server->config.type_urn[sizeof(server->config.type_urn) - 1] = '\0';
    if (server->config.max_acl_records == 0 ||
        server->config.max_acl_records > GB_SERVER_MAX_ACL_RECORDS)
        server->config.max_acl_records = GB_SERVER_MAX_ACL_RECORDS;
    if (server->config.model_id_len > sizeof(server->config.model_id))
        server->config.model_id_len = sizeof(server->config.model_id);
    if (server->config.model_id_len == 0) {
        gb_default_model_id_for_category(server->config.category_id, server->config.model_id);
        server->config.model_id_len = 11;
    }
    if (server->config.max_model_size == 0) server->config.max_model_size = GB_DEFAULT_MAX_MODEL_SIZE;
    if (server->config.brand_id[0] == '\0') copy_string(server->config.brand_id, 2, "0");
    if (server->config.description_code[0] == '\0')
        copy_string(server->config.description_code, 4, "000");
    if (server->config.category_id[0] == '\0' ||
        server->config.category_id[1] == '\0')
        copy_string(server->config.category_id, 3, "00");
    if (server->config.pake_salt_len == 0) {
        gb_platform_random(server->config.pake_salt, 16);
        server->config.pake_salt_len = 16;
    }
    if (server->config.pake_salt_len > sizeof(server->config.pake_salt))
        server->config.pake_salt_len = sizeof(server->config.pake_salt);
    if (server->config.static_passcode[0] == '\0')
        gb_server_generate_passcode(server->config.static_passcode);

    server->user = user;
    server->send = send;
    server->product = product;
    if (!gb_runtime_model_build(product, &server->runtime_model)) {
        free(server);
        return NULL;
    }
    server->model_def = &server->runtime_model;
    if (!gb_runtime_store_init(server->model_def, &server->model)) {
        gb_runtime_model_free(&server->runtime_model);
        free(server);
        return NULL;
    }
    gb_buf model_buf;
    gb_buf_init(&model_buf);
    if (!gb_runtime_encode_cbor(server->model_def, server->config.model_id,
                              server->config.model_id_len, &model_buf)) {
        gb_buf_free(&model_buf);
        gb_runtime_store_free(&server->model);
        gb_runtime_model_free(&server->runtime_model);
        free(server);
        return NULL;
    }
    server->model_data_len = model_buf.len;
    server->model_data = (uint8_t *)malloc(model_buf.len ? model_buf.len : 1);
    if (!server->model_data) {
        gb_buf_free(&model_buf);
        gb_runtime_store_free(&server->model);
        gb_runtime_model_free(&server->runtime_model);
        free(server);
        return NULL;
    }
    if (model_buf.len) memcpy(server->model_data, model_buf.data, model_buf.len);
    gb_buf_free(&model_buf);

    uint64_t now = gb_platform_monotonic_ms();
    if (server->config.association_window_initially_open) {
        server->window_open = true;
        server->has_window_deadline = true;
        server->window_deadline_ms = now + (uint64_t)server->config.association_window_duration_sec * 1000u;
    }
    register_server(server);
    gb_server_log(server, GB_LOG_INFO, "服务", "设备服务已创建", server->config.name, NULL);
    return server;
}

void gb_server_destroy(gb_server *server)
{
    if (!server) return;
    server->shutting_down = true;
    for (size_t i = 0; i < GB_SERVER_MAX_PEERS; i++) release_peer_context(&server->peers[i]);
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        if (server->sessions[i].active)
            memset(server->sessions[i].cipher.session_key, 0, 16);
    }
    memset(&server->association, 0, sizeof(server->association));
    memset(&server->pending_session, 0, sizeof(server->pending_session));
    gb_runtime_store_free(&server->model);
    gb_runtime_model_free(&server->runtime_model);
    server->model_def = NULL;
    server->product = NULL;
    free(server->model_data);
    server->model_data = NULL;
    unregister_server(server);
    memset(server, 0, sizeof(*server));
    free(server);
}

const gb_server_config *gb_server_get_config(const gb_server *server)
{
    return server ? &server->config : NULL;
}

const gb_value *gb_server_get_property_value_const(const gb_server *server,
                                                   uint8_t service_iid,
                                                   uint8_t property_iid)
{
    return server ? gb_runtime_property_value_const(&server->model, service_iid,
                                                    property_iid) : NULL;
}

void gb_server_set_log_callback(gb_server *server, gb_server_log_fn fn, void *user)
{
    if (!server) return;
    server->log_fn = fn;
    server->log_user = user;
}

void gb_server_set_state_callback(gb_server *server, gb_server_state_fn fn, void *user)
{
    if (!server) return;
    server->state_fn = fn;
    server->state_user = user;
}

void gb_server_set_acl_callback(gb_server *server, gb_server_acl_fn fn, void *user)
{
    if (!server) return;
    server->acl_fn = fn;
    server->acl_user = user;
}

bool gb_server_set_acl(gb_server *server, const gb_acl_record *records, size_t count)
{
    if (!server || count > GB_SERVER_MAX_ACL_RECORDS || (count > 0 && !records))
        return false;
    memset(server->acl, 0, sizeof(server->acl));
    if (count > 0) memcpy(server->acl, records, count * sizeof(*records));
    server->acl_count = count;
    if (count > 0) {
        server->window_open = false;
        server->has_window_deadline = false;
    }
    return true;
}

size_t gb_server_acl_count(const gb_server *server)
{
    return server ? server->acl_count : 0;
}

const gb_acl_record *gb_server_acl_at(const gb_server *server, size_t index)
{
    if (!server || index >= server->acl_count) return NULL;
    return &server->acl[index];
}

bool gb_server_set_action_handler(gb_server *server, uint8_t service_iid,
                                  uint8_t action_iid,
                                  gb_action_handler_fn handler, void *user)
{
    if (!server) return false;
    if (!handler) {
        for (size_t i = 0; i < GB_SERVER_MAX_ACTION_HANDLERS; i++) {
            if (server->handlers[i].in_use &&
                server->handlers[i].service_iid == service_iid &&
                server->handlers[i].action_iid == action_iid) {
                server->handlers[i].in_use = false;
                return true;
            }
        }
        return false;
    }
    for (size_t i = 0; i < GB_SERVER_MAX_ACTION_HANDLERS; i++) {
        if (server->handlers[i].in_use &&
            server->handlers[i].service_iid == service_iid &&
            server->handlers[i].action_iid == action_iid) {
            server->handlers[i].fn = handler;
            server->handlers[i].user = user;
            return true;
        }
    }
    for (size_t i = 0; i < GB_SERVER_MAX_ACTION_HANDLERS; i++) {
        if (!server->handlers[i].in_use) {
            server->handlers[i].in_use = true;
            server->handlers[i].service_iid = service_iid;
            server->handlers[i].action_iid = action_iid;
            server->handlers[i].fn = handler;
            server->handlers[i].user = user;
            return true;
        }
    }
    return false;
}

void gb_server_set_property_hooks(gb_server *server,
                                  gb_property_getter_fn getter,
                                  gb_property_setter_fn setter, void *user)
{
    if (!server) return;
    server->property_getter = getter;
    server->property_setter = setter;
    server->property_user = user;
}

void gb_server_set_netconfig_callback(gb_server *server,
                                      gb_server_netconfig_fn fn, void *user)
{
    if (!server) return;
    server->netconfig_fn = fn;
    server->netconfig_user = user;
}

/* ------------------------------------------------------------------ */
/* Timers / window / factory reset                                     */
/* ------------------------------------------------------------------ */
static void close_window_internal(gb_server *server, bool auto_close)
{
    if (!server->window_open && !server->has_window_deadline) return;
    server->window_open = false;
    server->has_window_deadline = false;
    memset(&server->association, 0, sizeof(server->association));
    server->cached_attest.valid = false;
    server->cached_provision.valid = false;
    gb_server_log(server, GB_LOG_INFO, "关联",
                  auto_close ? "配置关联窗口已超时关闭" : "配置关联窗口已关闭", "", NULL);
    gb_server_notify_state(server);
}

void gb_server_open_association_window(gb_server *server, uint64_t now_ms,
                                       uint32_t duration_sec)
{
    if (!server) return;
    if (duration_sec == 0) duration_sec = server->config.association_window_duration_sec;
    server->window_open = true;
    server->has_window_deadline = true;
    server->window_deadline_ms = now_ms + (uint64_t)duration_sec * 1000u;
    server->failed_attempts = 0;
    char detail[48];
    snprintf(detail, sizeof(detail), "有效时长 %u 秒", (unsigned)duration_sec);
    gb_server_log(server, GB_LOG_INFO, "关联", "配置关联窗口已打开", detail, NULL);
    gb_server_notify_state(server);
}

void gb_server_close_association_window(gb_server *server)
{
    if (!server) return;
    if (!server->window_open && !server->association.active) return;
    close_window_internal(server, false);
}

static void handle_pake_timeout(gb_server *server, gb_pending_association *pending)
{
    gb_peer peer = pending->peer;
    gb_did_context reply = pending->reply_did;
    bool pake2_sent = pending->pake2_sent;
    bool pake_completed = pending->pake_completed;
    memset(&server->association, 0, sizeof(server->association));
    uint8_t payload[2] = { GB_ASSOC_TIMEOUT, 0 };
    /* Payload is opcode 0x16 + error timeout. */
    gb_buf frame;
    gb_buf_init(&frame);
    gb_buf_append_byte(&frame, GB_OP_PAKE_RESULT);
    gb_buf_append_byte(&frame, payload[0]);
    gb_server_send_plain(server, &peer, &reply, frame.data, frame.len);
    gb_buf_free(&frame);
    gb_server_log(server, GB_LOG_WARNING, "关联", "PAKE 阶段超时", "已回复 ERR_TIMEOUT", &peer);
    if (pake2_sent && !pake_completed) gb_server_register_association_failure(server, "PAKE 阶段超时");
    else gb_server_notify_state(server);
}

void gb_server_tick(gb_server *server, uint64_t now_ms)
{
    if (!server) return;
    for (size_t i = 0; i < GB_SERVER_MAX_PEERS; i++) {
        if (server->peers[i].in_use)
            gb_reliable_tick(&server->peers[i].transport, now_ms);
    }
    if (server->pending_session.active && now_ms >= server->pending_session.expires_ms)
        gb_server_remove_pending_session(server, "会话协商超时");

    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        gb_session_state *session = &server->sessions[i];
        if (session->active && !session->closed &&
            now_ms - session->created_ms >= GB_SESSION_MAX_LIFETIME_MS) {
            gb_server_remove_session(server, session, "超过最大生存期");
        }
    }

    if (server->window_open && server->has_window_deadline &&
        now_ms >= server->window_deadline_ms) {
        close_window_internal(server, true);
    }

    if (server->association.active && !server->association.pake_completed &&
        now_ms >= server->association.pake_deadline_ms) {
        handle_pake_timeout(server, &server->association);
    }

    if (server->config.heartbeat_enabled && server->config.heartbeat_period > 0) {
        uint64_t period_ms = (uint64_t)server->config.heartbeat_period * 1000u;
        for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
            gb_session_state *session = &server->sessions[i];
            if (session->active && !session->closed &&
                now_ms - session->last_activity_ms >= period_ms) {
                uint8_t heartbeat = GB_OP_HEARTBEAT;
                if (gb_server_send_encrypted(server, session, &heartbeat, 1, false)) {
                    gb_server_log(server, GB_LOG_DEBUG, "心跳", "已发送心跳", "", &session->peer);
                }
            }
        }
    }
}

void gb_server_factory_reset(gb_server *server, uint64_t now_ms, bool open_window)
{
    if (!server) return;
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        if (server->sessions[i].active) {
            server->sessions[i].closed = true;
            memset(server->sessions[i].cipher.session_key, 0, 16);
            server->sessions[i].active = false;
        }
    }
    memset(&server->pending_session, 0, sizeof(server->pending_session));
    memset(&server->association, 0, sizeof(server->association));
    server->cached_attest.valid = false;
    server->cached_provision.valid = false;
    for (size_t i = 0; i < GB_SERVER_MAX_PEERS; i++)
        release_peer_context(&server->peers[i]);
    memset(server->acl, 0, sizeof(server->acl));
    server->acl_count = 0;
    gb_server_persist_acl(server);
    gb_runtime_store_reset_defaults(&server->model);
    server->time_synced = false;
    server->synced_utc = 0;
    server->sync_uptime_ms = 0;
    server->failed_attempts = 0;
    if (open_window) {
        server->window_open = true;
        server->has_window_deadline = true;
        server->window_deadline_ms =
            now_ms + (uint64_t)server->config.association_window_duration_sec * 1000u;
    } else {
        server->window_open = false;
        server->has_window_deadline = false;
    }
    gb_server_log(server, GB_LOG_WARNING, "关联", "设备已恢复出厂设置",
                  open_window ? "重新进入配置关联状态" : "", NULL);
    gb_server_notify_state(server);
}

/* ------------------------------------------------------------------ */
/* Local property/event APIs                                           */
/* ------------------------------------------------------------------ */
const gb_value *gb_server_property_value(gb_server *server,
                                         const gb_runtime_property *def)
{
    if (!server || !def) return NULL;
    if (server->property_getter) {
        gb_value *live = server->property_getter(server->property_user,
                                                 def->service_iid, def->iid);
        if (live) {
            if (gb_runtime_validate_property_value(def, live)) {
                (void)gb_runtime_set_property_value(&server->model,
                                                  def->service_iid, def->iid,
                                                  live, false);
                gb_value_free(live);
                return gb_runtime_property_value_const(&server->model,
                                                     def->service_iid, def->iid);
            }
            char detail[64];
            snprintf(detail, sizeof(detail), "S%u P%u", (unsigned)def->service_iid,
                     (unsigned)def->iid);
            gb_server_log(server, GB_LOG_WARNING, "业务", "属性钩子返回值不合法", detail, NULL);
            gb_value_free(live);
        }
    }
    return gb_runtime_property_value_const(&server->model, def->service_iid, def->iid);
}

void gb_server_report_property_internal(gb_server *server, const gb_runtime_property *def)
{
    const gb_value *value = gb_server_property_value(server, def);
    gb_buf wire;
    gb_buf_init(&wire);
    if (!value || !gb_server_encode_value_wire(def, value, &wire)) {
        gb_buf_free(&wire);
        gb_server_log(server, GB_LOG_ERROR, "业务", "属性上报编码失败", def->type_urn, NULL);
        return;
    }
    gb_buf payload;
    gb_buf_init(&payload);
    uint16_t tag = (uint16_t)(((uint16_t)def->service_iid << 8) | def->iid);
    bool ok = gb_buf_append_byte(&payload, GB_OP_PROPERTY_REPORT) &&
              gb_server_encode_business_tlv(&payload, tag, wire.data, wire.len);
    int sent_count = 0;
    if (ok) {
        for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
            gb_session_state *session = &server->sessions[i];
            if (session->active && !session->closed &&
                (session->permission & GB_ACL_PERMISSION_READ)) {
                if (gb_server_send_encrypted(server, session, payload.data, payload.len, false))
                    sent_count++;
            }
        }
    }
    char title[64];
    snprintf(title, sizeof(title), "上报属性 0x%04X", (unsigned)tag);
    gb_server_log(server, GB_LOG_INFO, "业务", title, def->type_urn ? def->type_urn : "", NULL);
    if (sent_count == 0)
        gb_server_log(server, GB_LOG_DEBUG, "业务", "当前无具备读权限的会话，未发送属性上报", "", NULL);
    gb_buf_free(&payload);
    gb_buf_free(&wire);
}

bool gb_server_set_property(gb_server *server, uint8_t service_iid,
                            uint8_t property_iid, const gb_value *value,
                            bool report)
{
    if (!server || !value) return false;
    const gb_runtime_property *def = gb_runtime_find_property(server->model_def, service_iid, property_iid);
    if (!def) return false;
    if (!gb_runtime_set_property_value(&server->model, service_iid, property_iid, value, false))
        return false;
    if (report && server->config.auto_report_changes && (def->access & GB_ACCESS_NOTIFY))
        gb_server_report_property_internal(server, def);
    gb_server_notify_state(server);
    return true;
}

void gb_server_report_property(gb_server *server, uint8_t service_iid,
                               uint8_t property_iid)
{
    if (!server) return;
    const gb_runtime_property *def = gb_runtime_find_property(server->model_def, service_iid, property_iid);
    if (def) gb_server_report_property_internal(server, def);
}

bool gb_server_emit_event(gb_server *server, uint8_t service_iid,
                          uint8_t event_iid, const gb_value *const *arguments)
{
    if (!server) return false;
    const gb_runtime_event *event = gb_runtime_find_event(server->model_def, service_iid, event_iid);
    if (!event) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "事件不存在", NULL, NULL);
        return false;
    }
    const gb_runtime_service *service = gb_runtime_find_service(server->model_def, service_iid);
    gb_buf nested;
    gb_buf_init(&nested);
    for (size_t i = 0; i < event->argument_count; i++) {
        const gb_runtime_property *prop = service
            ? gb_runtime_service_property_for_urn(service, event->arguments[i].type_urn) : NULL;
        if (!prop) continue;
        const gb_value *value = NULL;
        if (arguments && arguments[i]) value = arguments[i];
        if (!value) value = gb_server_property_value(server, prop);
        gb_value *owned = NULL;
        if (!value) {
            owned = gb_runtime_default_value(prop);
            value = owned;
        }
        gb_buf wire;
        gb_buf_init(&wire);
        if (value && gb_server_encode_value_wire(prop, value, &wire)) {
            uint8_t length[3];
            size_t length_len = 0;
            if (gb_var_length_encode((uint16_t)wire.len, length, &length_len)) {
                uint8_t tag = prop->iid;
                gb_buf_append_byte(&nested, tag);
                gb_buf_append(&nested, length, length_len);
                gb_buf_append(&nested, wire.data, wire.len);
            }
        }
        gb_buf_free(&wire);
        gb_value_free(owned);
    }
    gb_buf payload;
    gb_buf_init(&payload);
    uint16_t tag = (uint16_t)(((uint16_t)service_iid << 8) | event_iid);
    bool ok = gb_buf_append_byte(&payload, GB_OP_EVENT_REPORT) &&
              gb_server_encode_business_tlv(&payload, tag, nested.data, nested.len);
    if (ok) {
        for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
            gb_session_state *session = &server->sessions[i];
            if (session->active && !session->closed &&
                (session->permission & GB_ACL_PERMISSION_READ)) {
                (void)gb_server_send_encrypted(server, session, payload.data, payload.len, false);
            }
        }
    }
    char title[48];
    snprintf(title, sizeof(title), "上报事件 0x%04X", (unsigned)tag);
    gb_server_log(server, GB_LOG_INFO, "业务", title, event->type_urn ? event->type_urn : "", NULL);
    gb_buf_free(&payload);
    gb_buf_free(&nested);
    return ok;
}

void gb_server_snapshot_get(const gb_server *server, uint64_t now_ms,
                            gb_server_snapshot *out)
{
    if (!server || !out) return;
    memset(out, 0, sizeof(*out));
    out->window_open = server->window_open;
    out->window_deadline_ms = server->window_open || server->has_window_deadline
                                  ? server->window_deadline_ms : 0;
    out->failed_attempts = server->failed_attempts;
    bool no_oob = (server->config.capability & 0x003Fu) == 0;
    int32_t max_attempts = server->config.max_failed_attempts > 0
                              ? server->config.max_failed_attempts : (no_oob ? 5 : 20);
    out->max_failed_attempts = (uint32_t)max_attempts;
    out->acl_count = server->acl_count;
    size_t session_count = 0;
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++)
        if (server->sessions[i].active && !server->sessions[i].closed) session_count++;
    out->session_count = session_count;
    out->time_synced = server->time_synced;
    if (server->time_synced) {
        uint32_t utc = 0;
        (void)gb_server_current_utc(server, now_ms, &utc);
        out->current_utc = utc;
    }
}

bool gb_server_encode_qr(const gb_server *server, const char *host, uint16_t port,
                         char *out, size_t out_cap)
{
    if (!server || !host || !out) return false;
    const char *description = server->config.description_code[0]
                                  ? server->config.description_code : "000";
    const char *brand = server->config.brand_id[0] ? server->config.brand_id : "0";
    return gb_qr_encode_device(server->config.did, host, port,
                               server->config.static_passcode, server->config.capability,
                               brand, description, server->config.product_info_query_id,
                               out, out_cap);
}
