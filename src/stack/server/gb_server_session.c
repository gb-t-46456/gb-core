#include "gb_server_internal.h"

#include "gbcore/stack/platform/gb_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GB_SESSION_NEGOTIATION_TIMEOUT_MS 5000u

static void make_random_scalar(uint8_t scalar[32])
{
    for (int attempt = 0; attempt < 256; attempt++) {
        gb_platform_random(scalar, 32);
        /* Interpret as big-endian: ensure non-zero and < order. */
        bool zero = true;
        for (int i = 0; i < 32; i++) if (scalar[i] != 0) { zero = false; break; }
        if (!zero && gb_p256_scalar_is_valid(scalar)) return;
    }
    memset(scalar, 0, 32);
    scalar[31] = 1;
}

static bool session_id_in_use(const gb_server *server, uint16_t id)
{
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        const gb_session_state *s = &server->sessions[i];
        if (s->active && !s->closed && s->local_session_id == id) return true;
    }
    if (server->pending_session.active && server->pending_session.local_session_id == id)
        return true;
    return false;
}

static uint16_t make_unique_session_id(const gb_server *server)
{
    for (int attempt = 0; attempt < 256; attempt++) {
        uint8_t bytes[2];
        gb_platform_random(bytes, 2);
        uint16_t candidate = (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
        if (!session_id_in_use(server, candidate)) return candidate;
    }
    for (uint32_t value = 0; value <= 0xFFFFu; value++) {
        uint16_t candidate = (uint16_t)value;
        if (!session_id_in_use(server, candidate)) return candidate;
    }
    return 1;
}

static void send_session_rsp_error(gb_server *server, uint8_t code,
                                   const gb_did_context *reply_did, gb_peer *peer)
{
    (void)gb_server_send_response(server, GB_OP_SESSION_RSP, &code, 1,
                                  reply_did, peer, NULL);
}

void gb_server_handle_session_req(gb_server *server, const uint8_t *data,
                                  size_t len, const gb_did_context *reply_did,
                                  gb_peer *peer)
{
    uint64_t now = gb_platform_monotonic_ms();
    if (server->pending_session.active && now >= server->pending_session.expires_ms)
        gb_server_remove_pending_session(server, "会话协商超时");

    if (len != 1 + 4 + 33 + 16) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "会话", "SessionReq 格式错误", detail, peer);
        send_session_rsp_error(server, GB_SESSION_ERR_AUTH_FAILED, reply_did, peer);
        return;
    }
    uint8_t cipher_suite = data[0];
    const uint8_t *ltk_id = data + 1;
    const uint8_t *c_pub_key = data + 5;
    const uint8_t *c_pub_key_hmac = data + 38;
    if (cipher_suite != 0) {
        char detail[24];
        snprintf(detail, sizeof(detail), "CipherSuite %u", (unsigned)cipher_suite);
        gb_server_log(server, GB_LOG_WARNING, "会话", "不支持的密钥套件", detail, peer);
        send_session_rsp_error(server, GB_SESSION_ERR_AUTH_FAILED, reply_did, peer);
        return;
    }

    if (server->pending_session.active) {
        gb_pending_session *pending = &server->pending_session;
        if (gb_peer_equal(&pending->peer, peer) &&
            memcmp(pending->c_pub_key, c_pub_key, 33) == 0 &&
            pending->cached_response_len > 0) {
            char hex[12];
            gb_hex_encode(pending->ltk_id, 4, hex, false);
            char detail[32];
            snprintf(detail, sizeof(detail), "LTK_ID %s", hex);
            gb_server_log(server, GB_LOG_DEBUG, "会话", "重发缓存的 SessionRsp", detail, peer);
            (void)gb_server_send_response(server, GB_OP_SESSION_RSP,
                                          pending->cached_response,
                                          pending->cached_response_len,
                                          reply_did, peer, NULL);
            return;
        }
        gb_server_log(server, GB_LOG_WARNING, "会话", "会话建立繁忙", "", peer);
        send_session_rsp_error(server, GB_SESSION_ERR_BUSY, reply_did, peer);
        return;
    }

    const gb_acl_record *record = NULL;
    for (size_t i = 0; i < server->acl_count; i++) {
        if (memcmp(server->acl[i].ltk_id, ltk_id, 4) == 0) {
            record = &server->acl[i];
            break;
        }
    }
    if (!record) {
        char hex[12];
        gb_hex_encode(ltk_id, 4, hex, false);
        char detail[32];
        snprintf(detail, sizeof(detail), "LTK_ID %s", hex);
        gb_server_log(server, GB_LOG_WARNING, "会话", "LTK_ID 未找到", detail, peer);
        send_session_rsp_error(server, GB_SESSION_ERR_LTK_NOT_FOUND, reply_did, peer);
        return;
    }

    static const char auth_info[] = "auth_psk";
    uint8_t auth_key[32];
    gb_hkdf_sha256(record->ltk, 16, NULL, 0,
                   (const uint8_t *)auth_info, sizeof(auth_info) - 1,
                   auth_key, sizeof(auth_key));
    uint8_t computed_hmac[32];
    gb_hmac_sha256(auth_key, sizeof(auth_key), c_pub_key, 33, computed_hmac);
    if (!gb_ct_equal(computed_hmac + 16, c_pub_key_hmac, 16)) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "C_PubKey_HMAC 校验失败", "", peer);
        send_session_rsp_error(server, GB_SESSION_ERR_AUTH_FAILED, reply_did, peer);
        return;
    }

    gb_p256_point c_point;
    memset(&c_point, 0, sizeof(c_point));
    if (!gb_p256_decode_point(c_pub_key, 33, &c_point) ||
        c_point.infinity || !gb_p256_is_valid_public_point(&c_point)) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "C_PubKey 解码失败或无效点", "", peer);
        send_session_rsp_error(server, GB_SESSION_ERR_AUTH_FAILED, reply_did, peer);
        return;
    }

    uint8_t d_priv[32];
    gb_p256_point d_point;
    uint8_t d_pub_compressed[33];
    uint8_t secret[32];
    make_random_scalar(d_priv);
    if (!gb_p256_public_key(d_priv, &d_point) ||
        !gb_p256_encode_compressed(&d_point, d_pub_compressed) ||
        !gb_p256_ecdh(d_priv, &c_point, secret)) {
        gb_server_log(server, GB_LOG_ERROR, "会话", "会话密钥协商失败", "", peer);
        send_session_rsp_error(server, GB_SESSION_ERR_BUSY, reply_did, peer);
        memset(d_priv, 0, sizeof(d_priv));
        return;
    }
    memset(d_priv, 0, sizeof(d_priv));

    static const char session_info[] = "session";
    uint8_t key_material[32];
    gb_hkdf_sha256(secret, sizeof(secret), record->ltk, 16,
                   (const uint8_t *)session_info, sizeof(session_info) - 1,
                   key_material, sizeof(key_material));
    memset(secret, 0, sizeof(secret));
    uint8_t tk[16], sk[16];
    memcpy(tk, key_material, 16);
    memcpy(sk, key_material + 16, 16);
    memset(key_material, 0, sizeof(key_material));

    uint16_t local_session_id = make_unique_session_id(server);

    uint8_t finished_plain[16 + 2];
    memcpy(finished_plain, c_pub_key_hmac, 16);
    finished_plain[16] = (uint8_t)(local_session_id & 0xFFu);
    finished_plain[17] = (uint8_t)((local_session_id >> 8) & 0xFFu);
    static const uint8_t nonce_d[12] = { 0x44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t d_finished[18 + 8];
    size_t d_finished_len = 0;
    if (!gb_aes_ccm_seal(tk, nonce_d, sizeof(nonce_d), NULL, 0,
                         finished_plain, sizeof(finished_plain), 8,
                         d_finished, &d_finished_len) || d_finished_len != 26) {
        gb_server_log(server, GB_LOG_ERROR, "会话", "D_Finished 加密失败", "", peer);
        send_session_rsp_error(server, GB_SESSION_ERR_BUSY, reply_did, peer);
        memset(tk, 0, sizeof(tk));
        memset(sk, 0, sizeof(sk));
        return;
    }

    uint8_t response[1 + 33 + 26];
    response[0] = 0; /* success */
    memcpy(response + 1, d_pub_compressed, 33);
    memcpy(response + 34, d_finished, d_finished_len);
    size_t response_len = sizeof(response);

    gb_pending_session *pending = &server->pending_session;
    memset(pending, 0, sizeof(*pending));
    pending->active = true;
    pending->peer = *peer;
    memcpy(pending->ltk_id, record->ltk_id, 4);
    memcpy(pending->cfg_ltk_id, record->cfg_ltk_id, 4);
    pending->permission = record->permission;
    memcpy(pending->unit_id, record->unit_id, 11);
    memcpy(pending->unit_name, record->unit_name, 16);
    memcpy(pending->c_pub_key, c_pub_key, 33);
    memcpy(pending->c_pub_key_hmac, c_pub_key_hmac, 16);
    memcpy(pending->tk, tk, 16);
    memcpy(pending->sk, sk, 16);
    pending->local_session_id = local_session_id;
    pending->expires_ms = now + GB_SESSION_NEGOTIATION_TIMEOUT_MS;
    memcpy(pending->cached_response, response, response_len);
    pending->cached_response_len = response_len;
    memset(tk, 0, sizeof(tk));
    memset(sk, 0, sizeof(sk));

    char detail[48];
    snprintf(detail, sizeof(detail), "D_SessionID %u", (unsigned)local_session_id);
    gb_server_log(server, GB_LOG_INFO, "会话", "收到 SessionReq，回复 SessionRsp", detail, peer);
    (void)gb_server_send_response(server, GB_OP_SESSION_RSP, response, response_len,
                                  reply_did, peer, NULL);
    gb_server_notify_state(server);
}

static void clear_pending_after_failure(gb_server *server, uint16_t local_id,
                                        const char *reason, const gb_peer *peer)
{
    if (server->pending_session.active &&
        server->pending_session.local_session_id == local_id) {
        memset(&server->pending_session, 0, sizeof(server->pending_session));
    }
    gb_server_log(server, GB_LOG_WARNING, "会话", "SessionFinish 校验失败，终止半开会话",
                  reason ? reason : "", peer);
    gb_server_notify_state(server);
}

void gb_server_handle_session_finish(gb_server *server, const uint8_t *data,
                                     size_t len, const gb_did_context *reply_did,
                                     gb_peer *peer)
{
    (void)reply_did;
    uint64_t now = gb_platform_monotonic_ms();
    if (!server->pending_session.active) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "收到 SessionFinish 但无半开会话", "", peer);
        return;
    }
    gb_pending_session *pending = &server->pending_session;
    if (!gb_peer_equal(&pending->peer, peer)) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "SessionFinish 来源与半开会话不一致", "", peer);
        return;
    }
    if (now >= pending->expires_ms) {
        gb_server_remove_pending_session(server, "会话协商超时");
        return;
    }
    uint16_t local_id = pending->local_session_id;
    if (len != 30) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "会话", "SessionFinish 长度错误", detail, peer);
        clear_pending_after_failure(server, local_id, "SessionFinish 格式错误", peer);
        return;
    }

    static const uint8_t nonce_c[12] = { 0x43, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t plaintext[22];
    size_t plain_len = 0;
    if (!gb_aes_ccm_open(pending->tk, nonce_c, sizeof(nonce_c), NULL, 0,
                         data, len, 8, plaintext, &plain_len)) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "C_Finished 解密失败", "", peer);
        clear_pending_after_failure(server, local_id, "C_Finished 解密失败", peer);
        return;
    }
    if (plain_len != 22) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "C_Finished 明文长度错误", "", peer);
        clear_pending_after_failure(server, local_id, "C_Finished 明文长度错误", peer);
        return;
    }
    if (!gb_ct_equal(plaintext, pending->c_pub_key_hmac, 16)) {
        gb_server_log(server, GB_LOG_WARNING, "会话", "C_Finished 中 C_PubKey_HMAC 不匹配", "", peer);
        clear_pending_after_failure(server, local_id, "C_Finished 校验失败", peer);
        return;
    }
    uint16_t c_session_id = (uint16_t)(plaintext[16] | ((uint16_t)plaintext[17] << 8));
    uint32_t utc = (uint32_t)plaintext[18] | ((uint32_t)plaintext[19] << 8) |
                   ((uint32_t)plaintext[20] << 16) | ((uint32_t)plaintext[21] << 24);

    gb_session_state *slot = NULL;
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        if (!server->sessions[i].active || server->sessions[i].closed) {
            slot = &server->sessions[i];
            break;
        }
    }
    if (!slot) {
        gb_server_log(server, GB_LOG_ERROR, "会话", "会话表已满，无法建立会话", "", peer);
        clear_pending_after_failure(server, local_id, "会话表已满", peer);
        return;
    }

    gb_pending_session completed = *pending;
    memset(slot, 0, sizeof(*slot));
    slot->active = true;
    slot->closed = false;
    slot->local_session_id = completed.local_session_id;
    slot->peer_session_id = c_session_id;
    slot->peer = completed.peer;
    memcpy(slot->ltk_id, completed.ltk_id, 4);
    slot->permission = completed.permission;
    memcpy(slot->unit_id, completed.unit_id, 11);
    memcpy(slot->unit_name, completed.unit_name, 16);
    slot->created_ms = now;
    slot->last_activity_ms = now;
    slot->tx_msg_id = 1;
    slot->rx_msg_id = 0;
    gb_session_cipher_init(&slot->cipher, completed.sk, completed.local_session_id,
                           c_session_id, 1);
    /* Non-IP bearers (BLE/SLE/SLB) use a 4-byte MIC (Part 1 §8.8.3.3). */
    if (slot->peer.bearer != GB_PEER_BEARER_IP)
        gb_session_cipher_set_mic_length(&slot->cipher,
                                         GB_SESSION_MIC_LENGTH_NON_IP);

    memset(pending, 0, sizeof(*pending));
    char detail[96];
    snprintf(detail, sizeof(detail), "本地 SessionID %u，对端 SessionID %u",
             (unsigned)completed.local_session_id, (unsigned)c_session_id);
    gb_server_log(server, GB_LOG_INFO, "会话", "会话建立成功", detail, peer);
    if (completed.permission == GB_ACL_PERMISSION_ALL)
        (void)gb_server_sync_utc(server, utc, now);
    memset(&completed, 0, sizeof(completed));
    gb_server_notify_state(server);
    gb_server_ota_on_session_established(server, slot);
}
