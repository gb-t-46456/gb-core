#include "gb_server_internal.h"

#include <stdio.h>
#include <string.h>

/* NetConfigReq TLV8 tags (Part 1 §8.10.2). */
#define GB_NETCONFIG_TAG_SSID 0x01u
#define GB_NETCONFIG_TAG_PASSWORD 0x02u
#define GB_NETCONFIG_TAG_COUNTRY 0x03u
#define GB_NETCONFIG_TAG_BSSID 0x04u
#define GB_NETCONFIG_TAG_CHANNEL 0x05u
#define GB_NETCONFIG_TAG_VENDOR 0x0Fu

static bool is_upper_alpha(uint8_t c)
{
    return c >= 'A' && c <= 'Z';
}

/* Parses NetConfigReq TLV8 payload. Unknown tags are ignored; malformed
 * optional fields are ignored; missing or malformed required fields fail. */
static bool parse_netconfig_tlv(const uint8_t *data, size_t len,
                                gb_netconfig_request *out)
{
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    bool has_ssid = false;
    bool has_password = false;
    size_t offset = 0;
    while (offset < len) {
        if (len - offset < 2) return false;
        uint8_t tag = data[offset];
        uint8_t field_len = data[offset + 1];
        offset += 2;
        if (field_len > len - offset) return false;
        const uint8_t *value = data + offset;
        offset += field_len;
        switch (tag) {
        case GB_NETCONFIG_TAG_SSID:
            if (field_len < 1 || field_len > GB_NETCONFIG_SSID_MAX || has_ssid)
                return false;
            memcpy(out->ssid, value, field_len);
            out->ssid[field_len] = '\0';
            out->ssid_len = field_len;
            has_ssid = true;
            break;
        case GB_NETCONFIG_TAG_PASSWORD:
            if (field_len < 8 || field_len > GB_NETCONFIG_PASSWORD_MAX ||
                has_password)
                return false;
            memcpy(out->password, value, field_len);
            out->password[field_len] = '\0';
            out->password_len = field_len;
            has_password = true;
            break;
        case GB_NETCONFIG_TAG_COUNTRY:
            if (field_len == 2 && is_upper_alpha(value[0]) &&
                is_upper_alpha(value[1])) {
                out->has_country = true;
                out->country[0] = (char)value[0];
                out->country[1] = (char)value[1];
                out->country[2] = '\0';
            }
            break;
        case GB_NETCONFIG_TAG_BSSID:
            if (field_len == 6) {
                out->has_bssid = true;
                memcpy(out->bssid, value, 6);
            }
            break;
        case GB_NETCONFIG_TAG_CHANNEL:
            if (field_len == 2) {
                out->has_channel = true;
                out->channel = (uint16_t)(value[0] | ((uint16_t)value[1] << 8));
            }
            break;
        case GB_NETCONFIG_TAG_VENDOR:
            out->vendor_data = value;
            out->vendor_data_len = field_len;
            break;
        default:
            break;
        }
    }
    return has_ssid && has_password;
}

void gb_server_handle_netconfig_req(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session)
{
    if (!server || !session || !peer) return;
    uint8_t retcode = GB_NETCONFIG_ERR_BAND_UNSUPPORTED;
    if (peer->bearer == GB_PEER_BEARER_IP) {
        gb_server_log(server, GB_LOG_WARNING, "配网",
                      "会话内收到 NetConfigReq，但当前承载不是 BLE/SLE，拒绝", "", peer);
    } else if (session->permission != GB_ACL_PERMISSION_ALL) {
        gb_server_log(server, GB_LOG_WARNING, "配网",
                      "会话权限不足（需要配置权限），拒绝 NetConfigReq", "", peer);
    } else {
        gb_netconfig_request request;
        if (!parse_netconfig_tlv(data, len, &request)) {
            char detail[32];
            snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
            gb_server_log(server, GB_LOG_WARNING, "配网", "NetConfigReq 格式错误", detail, peer);
        } else if (!server->netconfig_fn) {
            gb_server_log(server, GB_LOG_WARNING, "配网",
                          "未注册配网回调，无法处理 NetConfigReq", request.ssid, peer);
        } else {
            retcode = server->netconfig_fn(server->netconfig_user, peer, &request);
            char detail[160];
            snprintf(detail, sizeof(detail), "SSID %s，RetCode %u",
                     request.ssid, (unsigned)retcode);
            gb_server_log(server, retcode == GB_NETCONFIG_SUCCESS ? GB_LOG_INFO : GB_LOG_WARNING,
                          "配网", retcode == GB_NETCONFIG_SUCCESS
                                    ? "已接受 NetConfigReq，回复 NetConfigResp"
                                    : "拒绝 NetConfigReq，回复 NetConfigResp",
                          detail, peer);
        }
    }
    uint8_t status_report = (retcode == GB_NETCONFIG_SUCCESS &&
                             server->config.netconfig_status_report) ? 1u : 0u;
    uint8_t response[2] = { retcode, status_report };
    (void)gb_server_send_response(server, GB_OP_NETCONFIG_RSP, response,
                                  sizeof(response), reply_did, peer, session);
}

bool gb_server_report_netconfig_result(gb_server *server, uint8_t status_code)
{
    if (!server) return false;
    gb_session_state *target = NULL;
    for (size_t i = 0; i < GB_SERVER_MAX_SESSIONS; i++) {
        gb_session_state *candidate = &server->sessions[i];
        if (!candidate->active || candidate->closed) continue;
        if (candidate->peer.bearer == GB_PEER_BEARER_IP) continue;
        if (!target || candidate->last_activity_ms >= target->last_activity_ms)
            target = candidate;
    }
    if (!target) {
        gb_server_log(server, GB_LOG_WARNING, "配网",
                      "无活动的 BLE/SLE 加密会话，无法上报 NetConfigResult", "", NULL);
        return false;
    }
    uint8_t payload[2] = { GB_OP_NETCONFIG_RESULT, status_code };
    bool ok = gb_server_send_encrypted(server, target, payload, sizeof(payload), false);
    char detail[32];
    snprintf(detail, sizeof(detail), "StatusCode %u", (unsigned)status_code);
    gb_server_log(server, ok ? GB_LOG_INFO : GB_LOG_WARNING, "配网",
                  ok ? "已上报 NetConfigResult" : "NetConfigResult 发送失败",
                  detail, &target->peer);
    return ok;
}
