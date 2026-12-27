#include "gb_server_internal.h"

#include "gbcore/stack/platform/gb_platform.h"

#include <stdio.h>
#include <string.h>

/* IF-12 OTA TLV8 tags (Part 1 §8.12). */
#define GB_OTA_AVAIL_TAG_NEW_VERSION 0x01u
#define GB_OTA_AVAIL_TAG_RELEASE_NOTE 0x02u

#define GB_OTA_UPGRADE_TAG_SIZE 0x01u
#define GB_OTA_UPGRADE_TAG_HASH 0x02u
#define GB_OTA_UPGRADE_TAG_HASH_ALG 0x03u
#define GB_OTA_UPGRADE_TAG_CURRENT_VERSION 0x04u
#define GB_OTA_UPGRADE_TAG_NEW_VERSION 0x05u
#define GB_OTA_UPGRADE_TAG_URL 0x06u
#define GB_OTA_UPGRADE_TAG_RELEASE_NOTE 0x07u
#define GB_OTA_UPGRADE_TAG_EXTEND 0x08u

#define GB_OTA_UPGRADE_RSP_TAG_UPGRADE_READY 0x01u
#define GB_OTA_UPGRADE_RSP_TAG_JOB_ID 0x02u
#define GB_OTA_UPGRADE_RSP_TAG_DELAY 0x03u
#define GB_OTA_UPGRADE_RSP_TAG_REASON 0x04u

#define GB_OTA_PROGRESS_TAG_UPGRADE_STATUS 0x01u
#define GB_OTA_PROGRESS_TAG_JOB_ID 0x02u
#define GB_OTA_PROGRESS_TAG_ERRNO 0x03u
#define GB_OTA_PROGRESS_TAG_NEW_VERSION 0x04u

#define GB_OTA_VERSION_RSP_TAG_CURRENT_VERSION 0x01u

#define GB_OTA_HASH_LEN 32u

static bool session_can_read(const gb_session_state *session)
{
    return session && (session->permission & GB_ACL_PERMISSION_READ) != 0;
}

static bool session_can_control(const gb_session_state *session)
{
    return session && (session->permission & GB_ACL_PERMISSION_CONTROL) != 0;
}

static uint8_t clamp_progress(uint8_t progress)
{
    return progress > GB_OTA_PROGRESS_MAX ? (uint8_t)GB_OTA_PROGRESS_MAX : progress;
}

static void copy_text(char *dst, size_t cap, const char *src)
{
    if (!dst || cap == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t len = strlen(src);
    if (len >= cap) len = cap - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static void copy_ota_bytes(char *dst, size_t cap, const uint8_t *src, size_t len)
{
    if (!dst || cap == 0) return;
    if (!src || len == 0) {
        dst[0] = '\0';
        return;
    }
    if (len >= cap) len = cap - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static bool append_tlv8(gb_buf *out, uint8_t tag, const uint8_t *value, size_t len)
{
    if (len > 0xFFu) return false;
    return gb_buf_append_byte(out, tag) &&
           gb_buf_append_byte(out, (uint8_t)len) &&
           (len == 0 || gb_buf_append(out, value, len));
}

static uint8_t next_txid(gb_server *server)
{
    uint8_t txid = server->ota.next_txid;
    if (txid == 0) txid = 1;
    server->ota.next_txid = (uint8_t)(txid == 255u ? 1u : txid + 1u);
    return txid;
}

static uint32_t next_job_id(gb_server *server)
{
    for (int attempt = 0; attempt < 16; attempt++) {
        uint32_t candidate = 0;
        gb_platform_random((uint8_t *)&candidate, sizeof(candidate));
        if (candidate == 0) continue;
        if (server->ota.has_task && candidate == server->ota.job_id) continue;
        return candidate;
    }
    uint32_t fallback = server->ota.job_id + 1u;
    if (fallback == 0) fallback = 1u;
    return fallback;
}

static bool internal_status(const gb_server *server, gb_ota_status *out)
{
    memset(out, 0, sizeof(*out));
    out->has_task = server->ota.has_task;
    out->job_id = server->ota.job_id;
    copy_text(out->new_version, sizeof(out->new_version), server->ota.new_version);
    out->progress = clamp_progress(server->ota.progress);
    out->has_upgrade_status = server->ota.has_upgrade_status;
    out->upgrade_status = server->ota.upgrade_status;
    out->has_errno = server->ota.has_errno;
    out->errno_code = server->ota.errno_code;
    return out->has_task || out->has_upgrade_status;
}

static void normalize_status(gb_ota_status *status)
{
    status->progress = clamp_progress(status->progress);
    status->new_version[GB_OTA_VERSION_MAX] = '\0';
}

/* ------------------------------------------------------------------ */
/* Callbacks                                                           */
/* ------------------------------------------------------------------ */
void gb_server_set_ota_callbacks(gb_server *server,
                                 const gb_server_ota_ops *ops, void *user)
{
    if (!server) return;
    if (ops) server->ota.ops = *ops;
    else memset(&server->ota.ops, 0, sizeof(server->ota.ops));
    server->ota.ops_user = user;
}

/* ------------------------------------------------------------------ */
/* 0x62 / 0x63 Available update report                                 */
/* ------------------------------------------------------------------ */
bool gb_server_ota_report_available(gb_server *server, bool has_update,
                                    const char *new_version,
                                    const char *release_note)
{
    if (!server) return false;
    size_t version_len = (has_update && new_version) ? strlen(new_version) : 0;
    size_t note_len = release_note ? strlen(release_note) : 0;
    if (has_update && (version_len == 0 || version_len > GB_OTA_VERSION_MAX)) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x62 上报缺少或非法 NewVersion", "", NULL);
        return false;
    }
    if (note_len > GB_OTA_RELEASE_NOTE_MAX) return false;

    uint8_t txid = next_txid(server);
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = gb_buf_append_byte(&payload, GB_OP_OTA_AVAILABLE_REQ) &&
              gb_buf_append_byte(&payload, txid) &&
              gb_buf_append_byte(&payload, has_update ? 1u : 0u);
    if (ok && has_update) {
        ok = append_tlv8(&payload, GB_OTA_AVAIL_TAG_NEW_VERSION,
                         (const uint8_t *)new_version, version_len);
    }
    if (ok && note_len > 0) {
        ok = append_tlv8(&payload, GB_OTA_AVAIL_TAG_RELEASE_NOTE,
                         (const uint8_t *)release_note, note_len);
    }
    int sent_count = 0;
    if (ok) {
        for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
            gb_session_state *session = &server->sessions[i];
            if (session->active && !session->closed && session_can_read(session)) {
                if (gb_server_send_encrypted(server, session, payload.data, payload.len, false))
                    sent_count++;
            }
        }
    }
    gb_buf_free(&payload);
    if (sent_count > 0) {
        server->ota.available_pending = true;
        server->ota.available_txid = txid;
    }
    char detail[96];
    snprintf(detail, sizeof(detail), "HasUpdate %u，TxID %u，发送 %d",
             has_update ? 1u : 0u, (unsigned)txid, sent_count);
    gb_server_log(server, sent_count > 0 ? GB_LOG_INFO : GB_LOG_WARNING, "OTA",
                  sent_count > 0 ? "已上报可升级版本信息" : "无可用的读权限会话，未发送 0x62",
                  detail, NULL);
    return sent_count > 0;
}

void gb_server_handle_ota_available_rsp(gb_server *server, const uint8_t *data,
                                        size_t len, const gb_did_context *reply_did,
                                        gb_peer *peer, gb_session_state *session)
{
    (void)reply_did;
    (void)session;
    if (!server || !data || len < 2) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x63 响应格式错误", "", peer);
        return;
    }
    uint8_t txid = data[0];
    uint8_t ret_code = data[1];
    char detail[64];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid, (unsigned)ret_code);
    if (!server->ota.available_pending || server->ota.available_txid != txid) {
        gb_server_log(server, GB_LOG_DEBUG, "OTA", "忽略未匹配的 0x63 响应", detail, peer);
        return;
    }
    server->ota.available_pending = false;
    gb_server_log(server, GB_LOG_INFO, "OTA", "收到可升级版本上报响应 0x63", detail, peer);
    if (server->ota.ops.available_result)
        server->ota.ops.available_result(server->ota.ops_user, ret_code);
}

/* ------------------------------------------------------------------ */
/* 0x64 / 0x65 Current software version                                */
/* ------------------------------------------------------------------ */
void gb_server_handle_ota_version_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer, gb_session_state *session)
{
    if (!server || !session) return;
    if (!data || len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x64 请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    uint8_t ret_code = GB_OTA_SUCCESS;
    char version[GB_OTA_VERSION_MAX + 1];
    version[0] = '\0';
    if (!session_can_read(session)) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "会话权限不足，拒绝 0x64", "", peer);
        ret_code = GB_OTA_ERR_UNAUTHORIZED;
    } else if (!server->ota.ops.get_current_version) {
        ret_code = GB_OTA_ERR_NOT_SUPPORTED;
    } else if (!server->ota.ops.get_current_version(server->ota.ops_user, version,
                                                    sizeof(version))) {
        ret_code = GB_OTA_ERR_NOT_SUPPORTED;
    } else {
        version[GB_OTA_VERSION_MAX] = '\0';
        size_t version_len = strlen(version);
        if (version_len == 0 || version_len > GB_OTA_VERSION_MAX) {
            ret_code = GB_OTA_ERR_NOT_SUPPORTED;
        }
    }

    gb_buf response;
    gb_buf_init(&response);
    bool ok = gb_buf_append_byte(&response, txid) &&
              gb_buf_append_byte(&response, ret_code);
    if (ok && ret_code == GB_OTA_SUCCESS) {
        ok = append_tlv8(&response, GB_OTA_VERSION_RSP_TAG_CURRENT_VERSION,
                         (const uint8_t *)version, strlen(version));
    }
    if (ok) {
        (void)gb_server_send_response(server, GB_OP_OTA_VERSION_RSP, response.data,
                                      response.len, reply_did, peer, session);
    }
    char detail[96];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid,
             (unsigned)ret_code);
    gb_server_log(server, ret_code == GB_OTA_SUCCESS ? GB_LOG_INFO : GB_LOG_WARNING,
                  "OTA", "回复读取当前软件版本", detail, peer);
    gb_buf_free(&response);
}

/* ------------------------------------------------------------------ */
/* 0x66 / 0x67 Upgrade command                                         */
/* ------------------------------------------------------------------ */
static void send_upgrade_rsp(gb_server *server, uint8_t txid, uint8_t ret_code,
                             const gb_ota_upgrade_decision *decision,
                             bool has_job_id, uint32_t job_id,
                             const gb_did_context *reply_did, gb_peer *peer,
                             gb_session_state *session)
{
    gb_buf response;
    gb_buf_init(&response);
    bool ok = gb_buf_append_byte(&response, txid) &&
              gb_buf_append_byte(&response, ret_code);
    if (ok && ret_code == GB_OTA_SUCCESS && decision) {
        uint8_t ready = decision->upgrade_ready;
        if (ready > GB_OTA_READY_DELAY) ready = GB_OTA_READY_NO;
        ok = append_tlv8(&response, GB_OTA_UPGRADE_RSP_TAG_UPGRADE_READY, &ready, 1);
        if (ok && ready == GB_OTA_READY_NOW && has_job_id) {
            uint8_t id_bytes[4];
            id_bytes[0] = (uint8_t)(job_id & 0xFFu);
            id_bytes[1] = (uint8_t)((job_id >> 8) & 0xFFu);
            id_bytes[2] = (uint8_t)((job_id >> 16) & 0xFFu);
            id_bytes[3] = (uint8_t)((job_id >> 24) & 0xFFu);
            ok = append_tlv8(&response, GB_OTA_UPGRADE_RSP_TAG_JOB_ID, id_bytes, 4);
        } else if (ok && ready == GB_OTA_READY_DELAY) {
            uint32_t delay = decision->delay_seconds;
            uint8_t delay_bytes[4];
            delay_bytes[0] = (uint8_t)(delay & 0xFFu);
            delay_bytes[1] = (uint8_t)((delay >> 8) & 0xFFu);
            delay_bytes[2] = (uint8_t)((delay >> 16) & 0xFFu);
            delay_bytes[3] = (uint8_t)((delay >> 24) & 0xFFu);
            ok = append_tlv8(&response, GB_OTA_UPGRADE_RSP_TAG_DELAY, delay_bytes, 4);
        }
        size_t reason_len = decision->reason[0] ? strlen(decision->reason) : 0;
        if (ok && reason_len > 0) {
            if (reason_len > GB_OTA_REASON_MAX) reason_len = GB_OTA_REASON_MAX;
            ok = append_tlv8(&response, GB_OTA_UPGRADE_RSP_TAG_REASON,
                             (const uint8_t *)decision->reason, reason_len);
        }
    }
    if (ok) {
        (void)gb_server_send_response(server, GB_OP_OTA_UPGRADE_RSP, response.data,
                                      response.len, reply_did, peer, session);
    }
    gb_buf_free(&response);
}

static bool parse_upgrade_tlv(gb_server *server, const uint8_t *data, size_t len,
                              gb_ota_upgrade_request *request, uint8_t *ret_code)
{
    gb_tlv_list list;
    gb_tlv_list_init(&list);
    if (len > 0 && !gb_tlv8_decode(data, len, &list)) {
        gb_tlv_list_free(&list);
        *ret_code = GB_OTA_ERR_MISSING_PARAM;
        return false;
    }
    bool seen[9];
    memset(seen, 0, sizeof(seen));
    bool ok = true;
    uint8_t error = GB_OTA_SUCCESS;
    for (size_t i = 0; i < list.count && ok; i++) {
        const gb_tlv_item *item = &list.items[i];
        uint16_t tag = item->tag;
        if (tag < GB_OTA_UPGRADE_TAG_SIZE || tag > GB_OTA_UPGRADE_TAG_EXTEND)
            continue; /* Unknown tags are ignored. */
        if (seen[tag]) {
            error = GB_OTA_ERR_MISSING_PARAM;
            ok = false;
            break;
        }
        seen[tag] = true;
        const uint8_t *value = item->value;
        size_t value_len = item->length;
        switch (tag) {
        case GB_OTA_UPGRADE_TAG_SIZE:
            if (value_len != 4) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_size = true;
            request->size = (uint32_t)value[0] | ((uint32_t)value[1] << 8) |
                            ((uint32_t)value[2] << 16) | ((uint32_t)value[3] << 24);
            break;
        case GB_OTA_UPGRADE_TAG_HASH:
            if (value_len != GB_OTA_HASH_LEN) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_hash = true;
            memcpy(request->hash, value, GB_OTA_HASH_LEN);
            request->hash_len = GB_OTA_HASH_LEN;
            break;
        case GB_OTA_UPGRADE_TAG_HASH_ALG:
            if (value_len != 1) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            if (value[0] != GB_OTA_HASH_ALG_SM3 &&
                value[0] != GB_OTA_HASH_ALG_SHA256) {
                error = GB_OTA_ERR_NOT_SUPPORTED;
                ok = false;
                break;
            }
            request->has_hash_alg = true;
            request->hash_alg = value[0];
            break;
        case GB_OTA_UPGRADE_TAG_CURRENT_VERSION:
            if (value_len == 0 || value_len > GB_OTA_VERSION_MAX) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_current_version = true;
            copy_ota_bytes(request->current_version,
                           sizeof(request->current_version), value, value_len);
            break;
        case GB_OTA_UPGRADE_TAG_NEW_VERSION:
            if (value_len == 0 || value_len > GB_OTA_VERSION_MAX) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_new_version = true;
            copy_ota_bytes(request->new_version, sizeof(request->new_version),
                           value, value_len);
            break;
        case GB_OTA_UPGRADE_TAG_URL:
            if (value_len == 0 || value_len > GB_OTA_URL_MAX ||
                (value_len < 8 && memcmp(value, "https://",
                                         value_len < 8 ? value_len : 8) != 0)) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            if (value_len < 8 || memcmp(value, "https://", 8) != 0) {
                gb_server_log(server, GB_LOG_WARNING, "OTA",
                              "0x66 下载地址不是 HTTPS，拒绝", "", NULL);
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_url = true;
            copy_ota_bytes(request->url, sizeof(request->url), value, value_len);
            break;
        case GB_OTA_UPGRADE_TAG_RELEASE_NOTE:
            if (value_len > GB_OTA_RELEASE_NOTE_MAX) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_release_note = true;
            copy_ota_bytes(request->release_note, sizeof(request->release_note),
                           value, value_len);
            break;
        case GB_OTA_UPGRADE_TAG_EXTEND:
            if (value_len > GB_OTA_EXTEND_MAX) {
                error = GB_OTA_ERR_MISSING_PARAM;
                ok = false;
                break;
            }
            request->has_extend = true;
            request->extend_len = value_len;
            if (value_len > 0) memcpy(request->extend, value, value_len);
            break;
        default:
            break;
        }
    }
    gb_tlv_list_free(&list);
    if (!ok) {
        *ret_code = error;
        return false;
    }
    *ret_code = GB_OTA_SUCCESS;
    return true;
}

void gb_server_handle_ota_upgrade_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer, gb_session_state *session)
{
    if (!server || !session) return;
    if (!data || len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x66 请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    if (!session_can_control(session)) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "会话权限不足，拒绝 0x66", "", peer);
        send_upgrade_rsp(server, txid, GB_OTA_ERR_UNAUTHORIZED, NULL, false, 0,
                         reply_did, peer, session);
        return;
    }

    gb_ota_upgrade_request request;
    memset(&request, 0, sizeof(request));
    uint8_t parse_code = GB_OTA_SUCCESS;
    if (!parse_upgrade_tlv(server, data + 1, len - 1, &request, &parse_code)) {
        char detail[64];
        snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid,
                 (unsigned)parse_code);
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x66 升级指令参数非法",
                      detail, peer);
        send_upgrade_rsp(server, txid, parse_code, NULL, false, 0,
                         reply_did, peer, session);
        return;
    }
    if (!server->ota.ops.upgrade_request) {
        send_upgrade_rsp(server, txid, GB_OTA_ERR_NOT_SUPPORTED, NULL, false, 0,
                         reply_did, peer, session);
        return;
    }

    uint32_t job_id = next_job_id(server);
    gb_ota_upgrade_decision decision;
    memset(&decision, 0, sizeof(decision));
    uint8_t ret_code = server->ota.ops.upgrade_request(server->ota.ops_user, job_id,
                                                       &request, &decision);
    decision.reason[GB_OTA_REASON_MAX] = '\0';
    uint8_t ready = ret_code == GB_OTA_SUCCESS ? decision.upgrade_ready
                                               : GB_OTA_READY_NO;
    if (ready > GB_OTA_READY_DELAY) ready = GB_OTA_READY_NO;
    decision.upgrade_ready = ready;

    if (ret_code == GB_OTA_SUCCESS && ready == GB_OTA_READY_NOW) {
        server->ota.has_task = true;
        server->ota.job_id = job_id;
        copy_text(server->ota.new_version, sizeof(server->ota.new_version),
                  request.has_new_version ? request.new_version : "");
        server->ota.progress = 0;
        server->ota.has_upgrade_status = false;
        server->ota.upgrade_status = 0;
        server->ota.has_errno = false;
        server->ota.errno_code = 0;
        server->ota.progress_pending = false;
        server->ota.result_pending = false;
    }

    char detail[160];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u，Ready %u，JobID %u",
             (unsigned)txid, (unsigned)ret_code, (unsigned)ready,
             (unsigned)(ready == GB_OTA_READY_NOW && ret_code == GB_OTA_SUCCESS
                            ? job_id : 0));
    gb_server_log(server, ret_code == GB_OTA_SUCCESS ? GB_LOG_INFO : GB_LOG_WARNING,
                  "OTA", "回复升级指令 0x67", detail, peer);
    send_upgrade_rsp(server, txid, ret_code, &decision,
                     ret_code == GB_OTA_SUCCESS && ready == GB_OTA_READY_NOW,
                     job_id, reply_did, peer, session);
}

/* ------------------------------------------------------------------ */
/* 0x68/0x69, 0x6A/0x6B path B/C only (unsupported on path A)          */
/* ------------------------------------------------------------------ */
void gb_server_handle_ota_start_req(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session)
{
    if (!server || !session) return;
    if (!data || len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x68 请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    uint8_t ret_code = session_can_control(session) ? GB_OTA_ERR_NOT_SUPPORTED
                                                     : GB_OTA_ERR_UNAUTHORIZED;
    gb_buf response;
    gb_buf_init(&response);
    bool ok = gb_buf_append_byte(&response, txid) &&
              gb_buf_append_byte(&response, ret_code) &&
              gb_buf_append(&response, server->config.did, sizeof(server->config.did)) &&
              gb_buf_append_byte(&response, 1u);
    if (ok) {
        (void)gb_server_send_response(server, GB_OP_OTA_START_RSP, response.data,
                                      response.len, reply_did, peer, session);
    }
    gb_buf_free(&response);
    char detail[48];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid,
             (unsigned)ret_code);
    gb_server_log(server, GB_LOG_WARNING, "OTA", "路径 A 设备不支持 0x68", detail, peer);
}

void gb_server_handle_ota_transfer_req(gb_server *server, const uint8_t *data,
                                       size_t len, const gb_did_context *reply_did,
                                       gb_peer *peer, gb_session_state *session)
{
    if (!server || !session) return;
    if (!data || len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x6A 请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    uint8_t ret_code = session_can_control(session) ? GB_OTA_ERR_NOT_SUPPORTED
                                                     : GB_OTA_ERR_UNAUTHORIZED;
    gb_buf response;
    gb_buf_init(&response);
    bool ok = gb_buf_append_byte(&response, txid) &&
              gb_buf_append_byte(&response, ret_code) &&
              gb_buf_append(&response, server->config.did, sizeof(server->config.did)) &&
              gb_buf_append_u32_le(&response, 0u) &&
              gb_buf_append_u32_le(&response, 0u);
    if (ok) {
        (void)gb_server_send_response(server, GB_OP_OTA_TRANSFER_RSP, response.data,
                                      response.len, reply_did, peer, session);
    }
    gb_buf_free(&response);
    char detail[48];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid,
             (unsigned)ret_code);
    gb_server_log(server, GB_LOG_WARNING, "OTA", "路径 A 设备不支持 0x6A", detail, peer);
}

/* ------------------------------------------------------------------ */
/* 0x6D / 0x6E Status query                                            */
/* ------------------------------------------------------------------ */
void gb_server_handle_ota_status_req(gb_server *server, const uint8_t *data,
                                     size_t len, const gb_did_context *reply_did,
                                     gb_peer *peer, gb_session_state *session)
{
    if (!server || !session) return;
    if (!data || len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "OTA", "0x6D 请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    uint8_t ret_code = GB_OTA_SUCCESS;
    gb_ota_status status;
    memset(&status, 0, sizeof(status));
    bool has_status = false;

    if (!session_can_read(session)) {
        ret_code = GB_OTA_ERR_UNAUTHORIZED;
    } else {
        if (server->ota.ops.query_status) {
            has_status = server->ota.ops.query_status(server->ota.ops_user, &status);
        } else {
            has_status = internal_status(server, &status);
        }
        normalize_status(&status);
        if (!has_status) ret_code = GB_OTA_ERR_JOB_NOT_FOUND;
    }

    gb_buf response;
    gb_buf_init(&response);
    bool ok = gb_buf_append_byte(&response, txid) &&
              gb_buf_append_byte(&response, ret_code) &&
              gb_buf_append(&response, server->config.did, sizeof(server->config.did)) &&
              gb_buf_append_byte(&response, ret_code == GB_OTA_SUCCESS
                                               ? status.progress : 0u);
    if (ok && ret_code == GB_OTA_SUCCESS) {
        if (status.has_upgrade_status) {
            ok = append_tlv8(&response, GB_OTA_PROGRESS_TAG_UPGRADE_STATUS,
                             &status.upgrade_status, 1);
        }
        if (ok && status.has_task && status.job_id != 0) {
            uint8_t id_bytes[4];
            id_bytes[0] = (uint8_t)(status.job_id & 0xFFu);
            id_bytes[1] = (uint8_t)((status.job_id >> 8) & 0xFFu);
            id_bytes[2] = (uint8_t)((status.job_id >> 16) & 0xFFu);
            id_bytes[3] = (uint8_t)((status.job_id >> 24) & 0xFFu);
            ok = append_tlv8(&response, GB_OTA_PROGRESS_TAG_JOB_ID, id_bytes, 4);
        }
        if (ok && status.has_upgrade_status &&
            status.upgrade_status == GB_OTA_STATUS_FAILED && status.has_errno) {
            uint8_t errno_bytes[2] = {
                (uint8_t)(status.errno_code & 0xFFu),
                (uint8_t)((status.errno_code >> 8) & 0xFFu)
            };
            ok = append_tlv8(&response, GB_OTA_PROGRESS_TAG_ERRNO, errno_bytes, 2);
        }
        size_t version_len = strlen(status.new_version);
        if (ok && status.has_upgrade_status &&
            status.upgrade_status == GB_OTA_STATUS_SUCCESS && version_len > 0) {
            if (version_len > GB_OTA_VERSION_MAX) version_len = GB_OTA_VERSION_MAX;
            ok = append_tlv8(&response, GB_OTA_PROGRESS_TAG_NEW_VERSION,
                             (const uint8_t *)status.new_version, version_len);
        }
    }
    if (ok) {
        (void)gb_server_send_response(server, GB_OP_OTA_STATUS_RSP, response.data,
                                      response.len, reply_did, peer, session);
    }
    char detail[96];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u，Progress %u",
             (unsigned)txid, (unsigned)ret_code,
             (unsigned)(ret_code == GB_OTA_SUCCESS ? status.progress : 0u));
    gb_server_log(server, GB_LOG_INFO, "OTA", "回复进度及升级状态查询 0x6E",
                  detail, peer);
    gb_buf_free(&response);
}

/* ------------------------------------------------------------------ */
/* 0x6C Progress / result report                                       */
/* ------------------------------------------------------------------ */
static bool build_progress_payload(const gb_server *server, bool final_report,
                                   gb_buf *payload)
{
    if (!gb_buf_append_byte(payload, GB_OP_OTA_PROGRESS_REPORT) ||
        !gb_buf_append_byte(payload, clamp_progress(server->ota.progress))) {
        return false;
    }
    if (final_report && server->ota.has_upgrade_status) {
        if (!append_tlv8(payload, GB_OTA_PROGRESS_TAG_UPGRADE_STATUS,
                         &server->ota.upgrade_status, 1)) {
            return false;
        }
    }
    if (server->ota.has_task && server->ota.job_id != 0) {
        uint8_t id_bytes[4];
        id_bytes[0] = (uint8_t)(server->ota.job_id & 0xFFu);
        id_bytes[1] = (uint8_t)((server->ota.job_id >> 8) & 0xFFu);
        id_bytes[2] = (uint8_t)((server->ota.job_id >> 16) & 0xFFu);
        id_bytes[3] = (uint8_t)((server->ota.job_id >> 24) & 0xFFu);
        if (!append_tlv8(payload, GB_OTA_PROGRESS_TAG_JOB_ID, id_bytes, 4))
            return false;
    }
    if (final_report && server->ota.has_upgrade_status) {
        if (server->ota.upgrade_status == GB_OTA_STATUS_FAILED &&
            server->ota.has_errno) {
            uint8_t errno_bytes[2] = {
                (uint8_t)(server->ota.errno_code & 0xFFu),
                (uint8_t)((server->ota.errno_code >> 8) & 0xFFu)
            };
            if (!append_tlv8(payload, GB_OTA_PROGRESS_TAG_ERRNO, errno_bytes, 2))
                return false;
        }
        size_t version_len = strlen(server->ota.new_version);
        if (server->ota.upgrade_status == GB_OTA_STATUS_SUCCESS &&
            version_len > 0) {
            if (version_len > GB_OTA_VERSION_MAX) version_len = GB_OTA_VERSION_MAX;
            if (!append_tlv8(payload, GB_OTA_PROGRESS_TAG_NEW_VERSION,
                             (const uint8_t *)server->ota.new_version, version_len))
                return false;
        }
    }
    return true;
}

static int send_progress_payload(gb_server *server, const gb_buf *payload)
{
    int sent_count = 0;
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        gb_session_state *session = &server->sessions[i];
        if (session->active && !session->closed && session_can_read(session)) {
            if (gb_server_send_encrypted(server, session, payload->data,
                                         payload->len, false)) {
                sent_count++;
            }
        }
    }
    return sent_count;
}

bool gb_server_ota_report_progress(gb_server *server, uint8_t progress)
{
    if (!server) return false;
    server->ota.progress = clamp_progress(progress);
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = build_progress_payload(server, false, &payload);
    int sent_count = ok ? send_progress_payload(server, &payload) : 0;
    gb_buf_free(&payload);
    server->ota.progress_pending = sent_count == 0;
    char detail[64];
    snprintf(detail, sizeof(detail), "Progress %u，发送 %d",
             (unsigned)server->ota.progress, sent_count);
    gb_server_log(server, sent_count > 0 ? GB_LOG_INFO : GB_LOG_DEBUG, "OTA",
                  sent_count > 0 ? "已上报升级进度 0x6C" : "无读权限会话，0x6C 进度待发送",
                  detail, NULL);
    return sent_count > 0;
}

bool gb_server_ota_report_result(gb_server *server, bool success,
                                 uint16_t errno_code, const char *new_version)
{
    if (!server) return false;
    if (success) {
        if (new_version && *new_version) {
            copy_text(server->ota.new_version, sizeof(server->ota.new_version),
                      new_version);
        }
        if (!server->ota.new_version[0]) {
            gb_server_log(server, GB_LOG_WARNING, "OTA",
                          "成功结果缺少 NewVersion，未上报 0x6C", "", NULL);
            return false;
        }
        server->ota.progress = GB_OTA_PROGRESS_MAX;
        server->ota.has_upgrade_status = true;
        server->ota.upgrade_status = GB_OTA_STATUS_SUCCESS;
        server->ota.has_errno = false;
        server->ota.errno_code = 0;
    } else {
        server->ota.has_upgrade_status = true;
        server->ota.upgrade_status = GB_OTA_STATUS_FAILED;
        server->ota.has_errno = true;
        server->ota.errno_code = errno_code;
    }
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = build_progress_payload(server, true, &payload);
    int sent_count = ok ? send_progress_payload(server, &payload) : 0;
    gb_buf_free(&payload);
    server->ota.result_pending = sent_count == 0;
    if (sent_count > 0) server->ota.progress_pending = false;
    char detail[96];
    snprintf(detail, sizeof(detail), "Progress %u，Status %u，Errno %u，发送 %d",
             (unsigned)server->ota.progress,
             (unsigned)(success ? GB_OTA_STATUS_SUCCESS : GB_OTA_STATUS_FAILED),
             (unsigned)(success ? 0u : errno_code), sent_count);
    gb_server_log(server, sent_count > 0 ? GB_LOG_INFO : GB_LOG_DEBUG, "OTA",
                  sent_count > 0 ? "已上报升级最终结果 0x6C"
                                 : "无读权限会话，0x6C 最终结果待发送",
                  detail, NULL);
    return sent_count > 0;
}

void gb_server_ota_set_status(gb_server *server, const gb_ota_status *status)
{
    if (!server || !status) return;
    server->ota.has_task = status->has_task;
    server->ota.job_id = status->job_id;
    copy_text(server->ota.new_version, sizeof(server->ota.new_version),
              status->new_version);
    server->ota.progress = clamp_progress(status->progress);
    server->ota.has_upgrade_status = status->has_upgrade_status;
    server->ota.upgrade_status = status->upgrade_status;
    server->ota.has_errno = status->has_errno;
    server->ota.errno_code = status->errno_code;
    server->ota.progress_pending = false;
    server->ota.result_pending = false;
}

bool gb_server_ota_get_status(const gb_server *server, gb_ota_status *status)
{
    if (!server || !status) return false;
    return internal_status(server, status);
}

void gb_server_ota_on_session_established(gb_server *server,
                                          gb_session_state *session)
{
    if (!server || !session || !session->active || session->closed) return;
    if (!session_can_read(session)) return;
    bool final_report = server->ota.result_pending;
    if (!final_report && !server->ota.progress_pending) return;
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = build_progress_payload(server, final_report, &payload) &&
              gb_server_send_encrypted(server, session, payload.data, payload.len,
                                       false);
    gb_buf_free(&payload);
    if (!ok) return;
    if (final_report) {
        server->ota.result_pending = false;
        server->ota.progress_pending = false;
        gb_server_log(server, GB_LOG_INFO, "OTA", "已补报升级最终结果 0x6C", "",
                      &session->peer);
    } else {
        server->ota.progress_pending = false;
        gb_server_log(server, GB_LOG_INFO, "OTA", "已补报升级进度 0x6C", "",
                      &session->peer);
    }
}
