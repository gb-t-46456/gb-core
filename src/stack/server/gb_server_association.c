#include "gb_server_internal.h"

#include "gbcore/stack/codec/gb_codec.h"
#include "gbcore/stack/crypto/gb_crypto.h"
#include "gbcore/stack/platform/gb_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GB_ASSOC_CACHE_LIFETIME_MS 30000u
#define GB_PAKE_PHASE_TIMEOUT_MS 30000u
#define NO_OOB_PASSCODE "GB IISH PAKE NO-OOB V1"
#define NO_OOB_SALT "GB-IISH-NOOOB-V1"
#define NO_OOB_ITERATIONS 1000u

#define GB_PASSCODE_SOURCE_STATIC 0x00u
#define GB_PASSCODE_SOURCE_PRODUCT_DYNAMIC_PIN 0x01u
#define GB_PASSCODE_SOURCE_CONFIG_DYNAMIC_PIN 0x02u
#define GB_PASSCODE_SOURCE_SCAN_PRODUCT_QR 0x03u
#define GB_PASSCODE_SOURCE_SCAN_CONFIG_QR 0x04u
#define GB_PASSCODE_SOURCE_NFC 0x05u
#define GB_PASSCODE_SOURCE_NO_OOB 0xFFu

static const uint8_t GB_SPECIAL_CTR_ID[8] = {
    0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

static uint32_t effective_max_attempts(const gb_server *server)
{
    if (server->config.max_failed_attempts > 0)
        return (uint32_t)server->config.max_failed_attempts;
    bool no_oob = (server->config.capability & 0x003Fu) == 0;
    return no_oob ? 5u : 20u;
}

static bool is_no_oob(const gb_server *server)
{
    return (server->config.capability & 0x003Fu) == 0;
}

static bool source_supported(const gb_server *server, uint8_t source)
{
    uint16_t cap = server->config.capability;
    if (is_no_oob(server)) return source == GB_PASSCODE_SOURCE_NO_OOB;
    switch (source) {
    case GB_PASSCODE_SOURCE_STATIC:
        return (cap & GB_CAP_STATIC_PASSCODE) != 0;
    case GB_PASSCODE_SOURCE_PRODUCT_DYNAMIC_PIN:
        return (cap & GB_CAP_PRODUCT_PIN) != 0;
    case GB_PASSCODE_SOURCE_CONFIG_DYNAMIC_PIN:
        return (cap & GB_CAP_CONFIG_PIN) != 0;
    case GB_PASSCODE_SOURCE_SCAN_PRODUCT_QR:
        return (cap & GB_CAP_CONFIG_SCANS_PRODUCT_QR) != 0;
    case GB_PASSCODE_SOURCE_SCAN_CONFIG_QR:
        return (cap & GB_CAP_PRODUCT_SCANS_CONFIG_QR) != 0;
    case GB_PASSCODE_SOURCE_NFC:
        return (cap & GB_CAP_NFC) != 0;
    default:
        return false;
    }
}

static void send_error(gb_server *server, uint8_t opcode, uint8_t error,
                       const gb_did_context *reply_did, gb_peer *peer)
{
    (void)gb_server_send_response(server, opcode, &error, 1, reply_did, peer, NULL);
}

static void expire_window_if_needed(gb_server *server, uint64_t now)
{
    if (!server->window_open || !server->has_window_deadline) return;
    if (now < server->window_deadline_ms) return;
    server->window_open = false;
    server->has_window_deadline = false;
    memset(&server->association, 0, sizeof(server->association));
    server->cached_attest.valid = false;
    server->cached_provision.valid = false;
    gb_server_log(server, GB_LOG_INFO, "关联", "配置关联窗口已超时关闭", "", NULL);
    gb_server_notify_state(server);
}

void gb_server_clear_pending_association(gb_server *server, const char *reason)
{
    if (!server || !server->association.active) return;
    memset(&server->association, 0, sizeof(server->association));
    gb_server_log(server, GB_LOG_INFO, "关联", "终止当前配置关联流程",
                  reason ? reason : "", NULL);
    gb_server_notify_state(server);
}

void gb_server_register_association_failure(gb_server *server, const char *reason)
{
    if (!server || !server->window_open) return;
    server->failed_attempts++;
    uint32_t max_attempts = effective_max_attempts(server);
    char detail[192];
    snprintf(detail, sizeof(detail), "%u/%u：%s",
             (unsigned)server->failed_attempts, (unsigned)max_attempts,
             reason ? reason : "");
    gb_server_log(server, GB_LOG_WARNING, "关联", "关联失败尝试计数", detail, NULL);
    if (server->failed_attempts >= max_attempts) {
        memset(&server->association, 0, sizeof(server->association));
        server->window_open = false;
        server->has_window_deadline = false;
        char limit[48];
        snprintf(limit, sizeof(limit), "上限 %u", (unsigned)max_attempts);
        gb_server_log(server, GB_LOG_WARNING, "关联", "失败尝试达到上限，关闭配置关联窗口", limit, NULL);
    }
    gb_server_notify_state(server);
}

/* ------------------------------------------------------------------ */
/* PBKDFParamReq                                                       */
/* ------------------------------------------------------------------ */
void gb_server_handle_pbkdf_param_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer)
{
    uint64_t now = gb_platform_monotonic_ms();
    expire_window_if_needed(server, now);

    if (!server->window_open) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "配置关联窗口未打开", "", peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_WINDOW_CLOSED, reply_did, peer);
        return;
    }
    if (server->association.active) {
        if (!server->association.pake_completed) {
            gb_server_log(server, GB_LOG_WARNING, "关联", "已有 PAKE 会话进行中", "", peer);
            send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_BUSY, reply_did, peer);
            return;
        }
        memset(&server->association, 0, sizeof(server->association));
    }
    if (server->failed_attempts >= effective_max_attempts(server)) {
        char detail[32];
        snprintf(detail, sizeof(detail), "%u", (unsigned)server->failed_attempts);
        gb_server_log(server, GB_LOG_WARNING, "关联", "失败尝试次数已达上限", detail, peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_ATTEMPTS_EXCEEDED, reply_did, peer);
        return;
    }
    if (server->acl_count >= server->config.max_acl_records) {
        char detail[48];
        snprintf(detail, sizeof(detail), "%u/%u", (unsigned)server->acl_count,
                 (unsigned)server->config.max_acl_records);
        gb_server_log(server, GB_LOG_WARNING, "关联", "ACL 记录已满", detail, peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_ACL_FULL, reply_did, peer);
        return;
    }
    if (len != 35) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "关联", "PBKDFParamReq 长度错误", detail, peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        return;
    }
    const uint8_t *init_random = data;
    uint8_t cipher_suite = data[32];
    uint8_t passcode_source = data[33];
    uint8_t has_params = data[34];
    if (cipher_suite != 0 || (has_params != 0 && has_params != 1)) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "PBKDFParamReq 参数非法", "", peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        return;
    }
    if (!source_supported(server, passcode_source)) {
        char detail[32];
        snprintf(detail, sizeof(detail), "0x%02X", (unsigned)passcode_source);
        gb_server_log(server, GB_LOG_WARNING, "关联", "不支持的 PasscodeSource", detail, peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        return;
    }
    if (is_no_oob(server)) {
        if (passcode_source != GB_PASSCODE_SOURCE_NO_OOB) {
            send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_PARAM_INVALID, reply_did, peer);
            return;
        }
    } else if (passcode_source == GB_PASSCODE_SOURCE_NO_OOB) {
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        return;
    }

    uint8_t salt[32];
    size_t salt_len = 0;
    uint32_t iterations = 0;
    const uint8_t *passcode = NULL;
    size_t passcode_len = 0;
    uint8_t dynamic_passcode[12];
    memset(dynamic_passcode, 0, sizeof(dynamic_passcode));

    if (passcode_source == GB_PASSCODE_SOURCE_NO_OOB) {
        memcpy(salt, NO_OOB_SALT, sizeof(NO_OOB_SALT) - 1);
        salt_len = sizeof(NO_OOB_SALT) - 1;
        iterations = NO_OOB_ITERATIONS;
        passcode = (const uint8_t *)NO_OOB_PASSCODE;
        passcode_len = sizeof(NO_OOB_PASSCODE) - 1;
    } else if (passcode_source == GB_PASSCODE_SOURCE_PRODUCT_DYNAMIC_PIN ||
               passcode_source == GB_PASSCODE_SOURCE_CONFIG_DYNAMIC_PIN ||
               passcode_source == GB_PASSCODE_SOURCE_SCAN_CONFIG_QR) {
        gb_platform_random(salt, 16);
        salt_len = 16;
        iterations = 1;
        if (server->config.has_dynamic_passcode && server->config.dynamic_passcode[0] != '\0') {
            passcode = (const uint8_t *)server->config.dynamic_passcode;
            passcode_len = strlen(server->config.dynamic_passcode);
        } else {
            passcode = (const uint8_t *)server->config.static_passcode;
            passcode_len = strlen(server->config.static_passcode);
        }
    } else {
        salt_len = server->config.pake_salt_len;
        if (salt_len > 32) salt_len = 32;
        if (salt_len >= 16 && salt_len <= 32) {
            memcpy(salt, server->config.pake_salt, salt_len);
        } else if (salt_len > 32) {
            memcpy(salt, server->config.pake_salt, 32);
            salt_len = 32;
        } else {
            memcpy(salt, server->config.pake_salt, salt_len);
            memset(salt + salt_len, 0, 16 - salt_len);
            salt_len = 16;
        }
        uint32_t it = server->config.pake_iterations;
        if (it < 1000u) it = 1000u;
        if (it > 100000u) it = 100000u;
        iterations = it;
        passcode = (const uint8_t *)server->config.static_passcode;
        passcode_len = strlen(server->config.static_passcode);
    }
    (void)dynamic_passcode;

    gb_spake2_verifier verifier;
    memset(&verifier, 0, sizeof(verifier));
    if (!gb_spake2_derive_verifier(passcode, passcode_len, salt, salt_len,
                                   iterations, &verifier)) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "PAKE verifier 派生失败", "", peer);
        send_error(server, GB_OP_PBKDF_PARAM_RSP, GB_ASSOC_UNKNOWN, reply_did, peer);
        return;
    }

    uint8_t response[96];
    size_t response_len = 0;
    response[response_len++] = GB_ASSOC_SUCCESS;
    memcpy(response + response_len, init_random, 32);
    response_len += 32;
    uint8_t resp_random[32];
    gb_platform_random(resp_random, sizeof(resp_random));
    memcpy(response + response_len, resp_random, 32);
    response_len += 32;
    if (has_params == 0) {
        response[response_len++] = (uint8_t)(iterations & 0xFFu);
        response[response_len++] = (uint8_t)((iterations >> 8) & 0xFFu);
        response[response_len++] = (uint8_t)((iterations >> 16) & 0xFFu);
        response[response_len++] = (uint8_t)((iterations >> 24) & 0xFFu);
        response[response_len++] = (uint8_t)salt_len;
        memcpy(response + response_len, salt, salt_len);
        response_len += salt_len;
    }

    gb_pending_association *pending = &server->association;
    memset(pending, 0, sizeof(*pending));
    pending->active = true;
    pending->peer = *peer;
    memcpy(pending->request_payload, data, len);
    pending->request_len = len;
    memcpy(pending->response_payload, response, response_len);
    pending->response_len = response_len;
    memcpy(pending->init_random, init_random, 32);
    memcpy(pending->resp_random, resp_random, 32);
    pending->passcode_source = passcode_source;
    pending->has_params = has_params;
    memcpy(pending->salt, salt, salt_len);
    pending->salt_len = salt_len;
    pending->iterations = iterations;
    pending->verifier = verifier;
    gb_spake2_context(data, len, response, response_len, pending->context);
    pending->reply_did = *reply_did;
    pending->phase = 0;
    pending->created_ms = now;
    pending->pake_deadline_ms = now + GB_PAKE_PHASE_TIMEOUT_MS;
    server->cached_attest.valid = false;
    server->cached_provision.valid = false;

    char detail[96];
    snprintf(detail, sizeof(detail), "PasscodeSource 0x%02X，iter %u，salt %u 字节",
             (unsigned)passcode_source, (unsigned)iterations, (unsigned)salt_len);
    gb_server_log(server, GB_LOG_INFO, "关联", "收到 PBKDFParamReq，回复 PBKDFParamResp",
                  detail, peer);
    (void)gb_server_send_response(server, GB_OP_PBKDF_PARAM_RSP, response, response_len,
                                  reply_did, peer, NULL);
    gb_server_notify_state(server);
}

/* ------------------------------------------------------------------ */
/* Pake1                                                               */
/* ------------------------------------------------------------------ */
void gb_server_handle_pake1(gb_server *server, const uint8_t *data, size_t len,
                            const gb_did_context *reply_did, gb_peer *peer)
{
    gb_pending_association *pending = &server->association;
    if (!pending->active) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "收到 Pake1 但无进行中的 PAKE 会话", "", peer);
        return;
    }
    if (!gb_peer_equal(&pending->peer, peer) || pending->phase != 0 || pending->pake_completed) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "Pake1 状态不匹配，忽略", "", peer);
        return;
    }
    pending->reply_did = *reply_did;

    gb_p256_point point;
    bool point_ok = false;
    if (len == GB_P256_POINT_COMPRESSED_SIZE &&
        gb_p256_decode_point(data, len, &point)) {
        point_ok = !point.infinity && gb_p256_is_valid_public_point(&point);
    }
    if (!point_ok) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "关联", "Pake1 格式错误或 pA 无效", detail, peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_PAKE2, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }

    gb_spake2_responder round2;
    memset(&round2, 0, sizeof(round2));
    if (!gb_spake2_respond(&pending->verifier, data, len, NULL, pending->context, &round2)) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "PAKE 响应计算失败", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_PAKE2, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }

    uint8_t response[1 + GB_P256_POINT_COMPRESSED_SIZE + 32];
    response[0] = GB_ASSOC_SUCCESS;
    /* round2 stores pB uncompressed; compress it for the wire. */
    gb_p256_point pB;
    memset(&pB, 0, sizeof(pB));
    /* Decode from the responder's uncompressed encoding. */
    bool decoded = gb_p256_decode_point(round2.pB_uncompressed, 65, &pB);
    if (!decoded || !gb_p256_encode_compressed(&pB, response + 1)) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "PAKE pB 编码失败", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_PAKE2, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    memcpy(response + 1 + GB_P256_POINT_COMPRESSED_SIZE, round2.cB, 32);
    size_t response_len = sizeof(response);

    pending->phase = 1;
    pending->pake2_sent = true;
    pending->has_round2 = true;
    pending->round2 = round2;
    gb_server_log(server, GB_LOG_INFO, "关联", "收到 Pake1，回复 Pake2", "", peer);
    (void)gb_server_send_response(server, GB_OP_PAKE2, response, response_len,
                                  reply_did, peer, NULL);
    gb_server_notify_state(server);
}

/* ------------------------------------------------------------------ */
/* Pake3                                                               */
/* ------------------------------------------------------------------ */
void gb_server_handle_pake3(gb_server *server, const uint8_t *data, size_t len,
                            const gb_did_context *reply_did, gb_peer *peer)
{
    gb_pending_association *pending = &server->association;
    if (!pending->active) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "收到 Pake3 但无进行中的 PAKE 会话", "", peer);
        return;
    }
    if (!gb_peer_equal(&pending->peer, peer) || pending->phase != 1 || !pending->has_round2) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "Pake3 状态不匹配，忽略", "", peer);
        return;
    }
    pending->reply_did = *reply_did;

    bool verified = len == 32 && gb_spake2_verify_prover(&pending->round2, data);
    if (!verified) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "关联", "Pake3 确认值验证失败", detail, peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_PAKE_RESULT, GB_ASSOC_PAKE_CONFIRM_FAILED, reply_did, peer);
        gb_server_register_association_failure(server, "Pake3 确认值验证失败");
        return;
    }

    const uint8_t *ke = pending->round2.kae + 16;
    gb_spake2_key_material(ke, pending->i2r_key, pending->r2i_key,
                           pending->attest_challenge);
    pending->has_keys = true;
    pending->pake_completed = true;
    pending->phase = 2;
    gb_server_log(server, GB_LOG_INFO, "关联", "PAKE 阶段完成，回复 PakeResult", "", peer);
    uint8_t success = GB_ASSOC_SUCCESS;
    (void)gb_server_send_response(server, GB_OP_PAKE_RESULT, &success, 1,
                                  reply_did, peer, NULL);
    gb_server_notify_state(server);
}

/* ------------------------------------------------------------------ */
/* AttestReq                                                           */
/* ------------------------------------------------------------------ */
void gb_server_handle_attest_req(gb_server *server, const uint8_t *data,
                                 size_t len, const gb_did_context *reply_did,
                                 gb_peer *peer)
{
    uint64_t now = gb_platform_monotonic_ms();
    gb_cached_response *cache = &server->cached_attest;
    if (cache->valid && gb_peer_equal(&cache->peer, peer) && now < cache->expires_ms) {
        if (cache->request_len == len &&
            (len == 0 || memcmp(cache->request, data, len) == 0)) {
            gb_server_log(server, GB_LOG_DEBUG, "关联", "重发缓存的 AttestResp", "", peer);
            (void)gb_server_send_response(server, GB_OP_ATTEST_RSP,
                                          cache->response, cache->response_len,
                                          reply_did, peer, NULL);
            return;
        }
        if (!server->association.active) {
            gb_server_log(server, GB_LOG_WARNING, "关联", "重复 AttestReq 内容不同，忽略", "", peer);
            return;
        }
    }

    gb_pending_association *pending = &server->association;
    if (!pending->active) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "收到 AttestReq 但无已认证 PAKE 会话", "", peer);
        return;
    }
    if (!gb_peer_equal(&pending->peer, peer) || !pending->pake_completed) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "AttestReq 阶段不匹配，忽略", "", peer);
        return;
    }
    if (pending->attest_used) {
        if (pending->has_last_attest_request &&
            pending->last_attest_request_len == len &&
            (len == 0 || memcmp(pending->last_attest_request, data, len) == 0)) {
            gb_server_log(server, GB_LOG_DEBUG, "关联", "重发缓存的 AttestResp", "", peer);
            (void)gb_server_send_response(server, GB_OP_ATTEST_RSP,
                                          pending->last_attest_response,
                                          pending->last_attest_response_len,
                                          reply_did, peer, NULL);
        } else {
            gb_server_log(server, GB_LOG_WARNING, "关联", "AttestReq 已使用过，丢弃不同请求", "", peer);
        }
        return;
    }
    pending->reply_did = *reply_did;

    if (!pending->has_keys) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "PAKE 派生密钥缺失", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_DECRYPT_FAILED, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    if (len > GB_SERVER_PENDING_ATTEST_REQ_MAX) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "AttestReq 长度超限", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_DECRYPT_FAILED, reply_did, peer);
        gb_server_register_association_failure(server, "AttestReq 解密失败");
        return;
    }

    static const uint8_t nonce_req[12] = { 0x41, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t *plain = NULL;
    size_t plain_len = len > 8 ? len - 8 : 0;
    uint8_t *plain_buf = (uint8_t *)malloc(plain_len > 0 ? plain_len : 1);
    bool opened = false;
    if (plain_buf && len >= 8) {
        size_t out_len = 0;
        opened = gb_aes_ccm_open(pending->i2r_key, nonce_req, sizeof(nonce_req),
                                 NULL, 0, data, len, 8, plain_buf, &out_len) &&
                 out_len == 17;
        if (opened) {
            plain = plain_buf;
            plain_len = out_len;
        }
    }
    (void)plain;
    if (!opened) {
        free(plain_buf);
        gb_server_log(server, GB_LOG_WARNING, "关联", "AttestReq 解密失败或格式错误", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_DECRYPT_FAILED, reply_did, peer);
        gb_server_register_association_failure(server, "AttestReq 解密失败");
        return;
    }
    uint8_t nonce[16];
    memcpy(nonce, plain_buf, 16);
    uint8_t cert_chain_flag = plain_buf[16];
    free(plain_buf);
    if ((cert_chain_flag & 0xFEu) != 0) {
        char detail[24];
        snprintf(detail, sizeof(detail), "0x%02X", (unsigned)cert_chain_flag);
        gb_server_log(server, GB_LOG_WARNING, "关联", "AttestReq CertChainFlag 保留位非零", detail, peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_PARAM_INVALID, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    bool requests_chain = (cert_chain_flag & 0x01u) != 0;

    const gb_credentials *credentials = server->config.credentials;
    if (!credentials) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "本地未配置设备凭证", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_CERT_NOT_FOUND, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    if (requests_chain && (credentials->cert_chain_len == 0 || !credentials->cert_chain_der)) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "本地无设备证书链", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_CERT_NOT_FOUND, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    if (requests_chain && credentials->cert_chain_len > 0xFFFFu) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "证书链过长", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_UNKNOWN, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }

    uint8_t signature[64];
    if (!gb_credentials_sign_attestation(credentials, nonce, 16,
                                         pending->attest_challenge, signature)) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "设备认证签名失败", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_CERT_INVALID, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }

    size_t chain_field = requests_chain ? 2 + credentials->cert_chain_len : 0;
    size_t response_plain_len = sizeof(signature) + chain_field;
    uint8_t *response_plain = (uint8_t *)malloc(response_plain_len);
    if (!response_plain) {
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_UNKNOWN, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    memcpy(response_plain, signature, sizeof(signature));
    if (requests_chain) {
        response_plain[64] = (uint8_t)((credentials->cert_chain_len >> 8) & 0xFFu);
        response_plain[65] = (uint8_t)(credentials->cert_chain_len & 0xFFu);
        memcpy(response_plain + 66, credentials->cert_chain_der, credentials->cert_chain_len);
    }

    size_t encrypted_cap = response_plain_len + 8;
    uint8_t *encrypted = (uint8_t *)malloc(encrypted_cap);
    static const uint8_t nonce_resp[12] = { 0x42, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    size_t encrypted_len = 0;
    bool sealed = encrypted &&
                  gb_aes_ccm_seal(pending->r2i_key, nonce_resp, sizeof(nonce_resp),
                                  NULL, 0, response_plain, response_plain_len, 8,
                                  encrypted, &encrypted_len);
    free(response_plain);
    if (!sealed || 1 + encrypted_len > GB_SERVER_CACHED_RSP_MAX ||
        1 + encrypted_len > GB_SERVER_PENDING_ATTEST_RSP_MAX) {
        free(encrypted);
        gb_server_log(server, GB_LOG_ERROR, "关联", "AttestResp 加密失败", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_UNKNOWN, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    uint8_t *response = (uint8_t *)malloc(1 + encrypted_len);
    if (!response) {
        free(encrypted);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_ATTEST_RSP, GB_ASSOC_UNKNOWN, reply_did, peer);
        gb_server_notify_state(server);
        return;
    }
    response[0] = GB_ASSOC_SUCCESS;
    memcpy(response + 1, encrypted, encrypted_len);
    size_t response_len = 1 + encrypted_len;
    free(encrypted);

    pending->attest_used = true;
    pending->has_last_attest_request = true;
    memcpy(pending->last_attest_request, data, len);
    pending->last_attest_request_len = len;
    memcpy(pending->last_attest_response, response, response_len);
    pending->last_attest_response_len = response_len;

    cache->valid = true;
    cache->peer = *peer;
    memcpy(cache->request, data, len);
    cache->request_len = len;
    memcpy(cache->response, response, response_len);
    cache->response_len = response_len;
    cache->expires_ms = now + GB_ASSOC_CACHE_LIFETIME_MS;

    gb_server_log(server, GB_LOG_INFO, "关联", "收到 AttestReq，回复 AttestResp",
                  requests_chain ? "包含证书链" : "不包含证书链", peer);
    (void)gb_server_send_response(server, GB_OP_ATTEST_RSP, response, response_len,
                                  reply_did, peer, NULL);
    free(response);
    gb_server_notify_state(server);
}

/* ------------------------------------------------------------------ */
/* ProvisionConfig                                                     */
/* ------------------------------------------------------------------ */
static uint16_t provision_error(gb_server *server, gb_pending_association *pending,
                                uint8_t error, const gb_did_context *reply_did,
                                gb_peer *peer, uint16_t *response_len)
{
    memset(pending, 0, sizeof(*pending));
    send_error(server, GB_OP_PROVISION_RESULT, error, reply_did, peer);
    gb_server_notify_state(server);
    *response_len = 0;
    return error;
}

void gb_server_handle_provision_config(gb_server *server, const uint8_t *data,
                                       size_t len, const gb_did_context *reply_did,
                                       gb_peer *peer)
{
    uint64_t now = gb_platform_monotonic_ms();
    gb_cached_response *cache = &server->cached_provision;
    if (cache->valid && gb_peer_equal(&cache->peer, peer) && now < cache->expires_ms) {
        if (cache->request_len == len &&
            (len == 0 || memcmp(cache->request, data, len) == 0)) {
            gb_server_log(server, GB_LOG_DEBUG, "关联", "重发缓存的 ProvisionResult", "", peer);
            (void)gb_server_send_response(server, GB_OP_PROVISION_RESULT,
                                          cache->response, cache->response_len,
                                          reply_did, peer, NULL);
            return;
        }
        if (!server->association.active) {
            gb_server_log(server, GB_LOG_WARNING, "关联", "重复 ProvisionConfig 内容不同，忽略", "", peer);
            return;
        }
    }

    gb_pending_association *pending = &server->association;
    if (!pending->active) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "收到 ProvisionConfig 但无已认证 PAKE 会话", "", peer);
        return;
    }
    if (!gb_peer_equal(&pending->peer, peer) || !pending->pake_completed) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "ProvisionConfig 阶段不匹配，忽略", "", peer);
        return;
    }
    if (pending->provision_used) {
        if (pending->has_last_provision_request &&
            pending->last_provision_request_len == len &&
            (len == 0 || memcmp(pending->last_provision_request, data, len) == 0)) {
            gb_server_log(server, GB_LOG_DEBUG, "关联", "重发缓存的 ProvisionResult", "", peer);
            (void)gb_server_send_response(server, GB_OP_PROVISION_RESULT,
                                          pending->last_provision_response,
                                          pending->last_provision_response_len,
                                          reply_did, peer, NULL);
        } else {
            gb_server_log(server, GB_LOG_WARNING, "关联", "ProvisionConfig 已使用过，丢弃不同请求", "", peer);
        }
        return;
    }
    pending->reply_did = *reply_did;

    if (!pending->has_round2) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "PAKE 共享密钥缺失", "", peer);
        uint16_t dummy = 0;
        (void)provision_error(server, pending, GB_ASSOC_DECRYPT_FAILED, reply_did, peer, &dummy);
        return;
    }
    if (len > GB_SERVER_PENDING_PROV_REQ_MAX) {
        uint16_t dummy = 0;
        (void)provision_error(server, pending, GB_ASSOC_PARAM_INVALID, reply_did, peer, &dummy);
        return;
    }

    const uint8_t *kae = pending->round2.kae;
    uint8_t key_material[32];
    static const char provision_info[] = "provision";
    gb_hkdf_sha256(kae + 16, 16, kae, 32,
                   (const uint8_t *)provision_info, sizeof(provision_info) - 1,
                   key_material, sizeof(key_material));
    uint8_t ltk[16], sk[16];
    memcpy(ltk, key_material, 16);
    memcpy(sk, key_material + 16, 16);
    memset(key_material, 0, sizeof(key_material));

    static const uint8_t nonce_prov[12] = { 0x43, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    size_t plain_cap = len > 8 ? len - 8 : 0;
    uint8_t *plain = (uint8_t *)malloc(plain_cap > 0 ? plain_cap : 1);
    size_t plain_len = 0;
    bool opened = plain && len >= 8 &&
                  gb_aes_ccm_open(sk, nonce_prov, sizeof(nonce_prov), NULL, 0,
                                  data, len, 8, plain, &plain_len);
    if (!opened) {
        free(plain);
        gb_server_log(server, GB_LOG_WARNING, "关联", "ProvisionConfig 解密失败", "", peer);
        memset(pending, 0, sizeof(*pending));
        send_error(server, GB_OP_PROVISION_RESULT, GB_ASSOC_DECRYPT_FAILED, reply_did, peer);
        gb_server_register_association_failure(server, "ProvisionConfig 解密失败");
        return;
    }

    gb_tlv_list items;
    gb_tlv_list_init(&items);
    if (!gb_tlv8_decode(plain, plain_len, &items)) {
        gb_tlv_list_free(&items);
        free(plain);
        gb_server_log(server, GB_LOG_WARNING, "关联", "ProvisionConfig TLV8 解析失败", "", peer);
        uint16_t dummy = 0;
        (void)provision_error(server, pending, GB_ASSOC_PARAM_INVALID, reply_did, peer, &dummy);
        return;
    }
    free(plain);

    const uint8_t *did_value = NULL; size_t did_len = 0;
    const uint8_t *utc_value = NULL; size_t utc_len = 0;
    const uint8_t *unit_id_value = NULL; size_t unit_id_len = 0;
    const uint8_t *unit_name_value = NULL; size_t unit_name_len = 0;
    bool duplicate = false;
    for (size_t i = 0; i < items.count; i++) {
        const gb_tlv_item *item = &items.items[i];
        switch (item->tag) {
        case 0x00:
            if (did_value || item->length != 11) duplicate = true;
            else { did_value = item->value; did_len = item->length; }
            break;
        case 0x01:
            if (utc_value || item->length != 4) duplicate = true;
            else { utc_value = item->value; utc_len = item->length; }
            break;
        case 0x02:
            if (unit_id_value || item->length != 11) duplicate = true;
            else { unit_id_value = item->value; unit_id_len = item->length; }
            break;
        case 0x03:
            if (unit_name_value || item->length > 16 || !gb_utf8_valid(item->value, item->length))
                duplicate = true;
            else { unit_name_value = item->value; unit_name_len = item->length; }
            break;
        default:
            break;
        }
    }
    if (duplicate || !did_value || !utc_value || !unit_id_value ||
        did_len != 11 || utc_len != 4 || unit_id_len != 11) {
        gb_server_log(server, GB_LOG_WARNING, "关联", "ProvisionConfig 字段缺失或非法", "", peer);
        gb_tlv_list_free(&items);
        uint16_t dummy = 0;
        (void)provision_error(server, pending, GB_ASSOC_PARAM_INVALID, reply_did, peer, &dummy);
        return;
    }
    if (memcmp(did_value, server->config.did, 11) != 0) {
        char hex[24];
        gb_hex_encode(did_value, 11, hex, false);
        gb_server_log(server, GB_LOG_WARNING, "关联", "ProvisionConfig DID 与设备不匹配", hex, peer);
        gb_tlv_list_free(&items);
        uint16_t dummy = 0;
        (void)provision_error(server, pending, GB_ASSOC_PARAM_INVALID, reply_did, peer, &dummy);
        return;
    }

    uint8_t unit_name[16];
    memset(unit_name, 0, sizeof(unit_name));
    if (unit_name_value && unit_name_len > 0)
        memcpy(unit_name, unit_name_value, unit_name_len);
    uint8_t unit_id[11];
    memcpy(unit_id, unit_id_value, 11);
    uint32_t utc = (uint32_t)utc_value[0] | ((uint32_t)utc_value[1] << 8) |
                   ((uint32_t)utc_value[2] << 16) | ((uint32_t)utc_value[3] << 24);
    gb_tlv_list_free(&items);

    uint8_t digest[32];
    gb_sha256(ltk, sizeof(ltk), digest);
    uint8_t ltk_id[4];
    memcpy(ltk_id, digest, 4);

    size_t found = server->acl_count;
    for (size_t i = 0; i < server->acl_count; i++) {
        if (memcmp(server->acl[i].ltk_id, ltk_id, 4) == 0) { found = i; break; }
    }
    if (found == server->acl_count) {
        if (server->acl_count >= server->config.max_acl_records ||
            server->acl_count >= GB_SERVER_MAX_ACL_RECORDS) {
            gb_server_log(server, GB_LOG_WARNING, "关联", "ACL 记录已满", "", peer);
            uint16_t dummy = 0;
            (void)provision_error(server, pending, GB_ASSOC_ACL_FULL, reply_did, peer, &dummy);
            return;
        }
        found = server->acl_count++;
    }
    gb_acl_record *record = &server->acl[found];
    memset(record, 0, sizeof(*record));
    memcpy(record->cfg_ltk_id, ltk_id, 4);
    memcpy(record->ltk_id, ltk_id, 4);
    memcpy(record->ltk, ltk, 16);
    record->permission = GB_ACL_PERMISSION_ALL;
    memcpy(record->ctr_id, GB_SPECIAL_CTR_ID, 8);
    memcpy(record->unit_id, unit_id, 11);
    memcpy(record->unit_name, unit_name, 16);
    gb_server_persist_acl(server);
    (void)gb_server_sync_utc(server, utc, now);

    uint8_t encrypted_ltk_id[16];
    static const uint8_t nonce_result[12] = { 0x44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    size_t encrypted_len = 0;
    if (!gb_aes_ccm_seal(sk, nonce_result, sizeof(nonce_result), NULL, 0,
                         ltk_id, 4, 8, encrypted_ltk_id, &encrypted_len) ||
        encrypted_len != 12) {
        gb_server_log(server, GB_LOG_ERROR, "关联", "ProvisionResult 加密失败", "", peer);
        uint16_t dummy = 0;
        (void)provision_error(server, pending, GB_ASSOC_UNKNOWN, reply_did, peer, &dummy);
        return;
    }
    uint8_t response[1 + 12];
    response[0] = GB_ASSOC_SUCCESS;
    memcpy(response + 1, encrypted_ltk_id, encrypted_len);
    size_t response_len = 1 + encrypted_len;

    pending->provision_used = true;
    pending->has_last_provision_request = true;
    memcpy(pending->last_provision_request, data, len);
    pending->last_provision_request_len = len;
    memcpy(pending->last_provision_response, response, response_len);
    pending->last_provision_response_len = response_len;

    cache->valid = true;
    cache->peer = *peer;
    memcpy(cache->request, data, len);
    cache->request_len = len;
    memcpy(cache->response, response, response_len);
    cache->response_len = response_len;
    cache->expires_ms = now + GB_ASSOC_CACHE_LIFETIME_MS;

    (void)gb_server_send_response(server, GB_OP_PROVISION_RESULT, response, response_len,
                                  reply_did, peer, NULL);

    memset(pending, 0, sizeof(*pending));
    server->window_open = false;
    server->has_window_deadline = false;
    server->failed_attempts = 0;
    char ltk_hex[12], unit_hex[24];
    gb_hex_encode(ltk_id, 4, ltk_hex, false);
    gb_hex_encode(unit_id, 11, unit_hex, false);
    char detail[128];
    snprintf(detail, sizeof(detail), "LTK_ID %s，UnitID %s", ltk_hex, unit_hex);
    gb_server_log(server, GB_LOG_INFO, "关联", "配置关联完成", detail, peer);
    gb_server_notify_state(server);
}
