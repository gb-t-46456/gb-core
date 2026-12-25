#include "gb_server_internal.h"

#include "gbcore/stack/crypto/gb_crypto.h"
#include "gbcore/stack/platform/gb_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool session_can_read(const gb_session_state *session)
{
    return session && (session->permission & GB_ACL_PERMISSION_READ) != 0;
}

static bool session_can_control(const gb_session_state *session)
{
    return session && (session->permission & GB_ACL_PERMISSION_CONTROL) != 0;
}

static bool session_can_configure(const gb_session_state *session)
{
    return session && session->permission == GB_ACL_PERMISSION_ALL;
}

static bool property_readable(const gb_runtime_property *def)
{
    return (def->access & GB_ACCESS_READ) != 0;
}

static bool property_writable(const gb_runtime_property *def)
{
    return (def->access & GB_ACCESS_WRITE) != 0;
}

/* ------------------------------------------------------------------ */
/* AssocQuery (0x21 / 0x22)                                            */
/* ------------------------------------------------------------------ */
void gb_server_handle_assoc_query(gb_server *server, const uint8_t *data,
                                  size_t len, const gb_did_context *reply_did,
                                  gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len != 1) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "ACL", "AssocQuery 格式错误", detail, peer);
        return;
    }
    uint8_t mode = data[0];
    if (mode != 0x01 && mode != 0x02) {
        char detail[24];
        snprintf(detail, sizeof(detail), "mode %u", (unsigned)mode);
        gb_server_log(server, GB_LOG_WARNING, "ACL", "AssocQuery 查询模式非法", detail, peer);
        return;
    }
    if (!session_can_configure(session)) {
        gb_server_log(server, GB_LOG_WARNING, "ACL", "无 ALL 权限的会话执行 AssocQuery，拒绝", "", peer);
        uint8_t zero = 0;
        (void)gb_server_send_response(server, GB_OP_ASSOC_QUERY_RSP, &zero, 1,
                                      reply_did, peer, session);
        return;
    }
    size_t count = server->acl_count;
    if (count > 255) count = 255;
    gb_buf response;
    gb_buf_init(&response);
    gb_buf_append_byte(&response, (uint8_t)count);
    for (size_t i = 0; i < count; i++) {
        const gb_acl_record *record = &server->acl[i];
        if (mode == 0x01) {
            gb_buf_append(&response, record->ltk_id, 4);
        } else {
            gb_buf_append(&response, record->cfg_ltk_id, 4);
            gb_buf_append(&response, record->ltk_id, 4);
            gb_buf_append_byte(&response, record->permission);
            gb_buf_append(&response, record->ctr_id, 8);
            gb_buf_append(&response, record->unit_id, 11);
            gb_buf_append(&response, record->unit_name, 16);
        }
    }
    char detail[48];
    snprintf(detail, sizeof(detail), "模式 %u，%u 条", (unsigned)mode, (unsigned)count);
    gb_server_log(server, GB_LOG_INFO, "ACL", "回复关联记录查询", detail, peer);
    (void)gb_server_send_response(server, GB_OP_ASSOC_QUERY_RSP, response.data, response.len,
                                  reply_did, peer, session);
    gb_buf_free(&response);
}

/* ------------------------------------------------------------------ */
/* AssocDelete (0x23 / 0x24 / 0x25)                                    */
/* ------------------------------------------------------------------ */
void gb_server_handle_assoc_delete(gb_server *server, const uint8_t *data,
                                   size_t len, const gb_did_context *reply_did,
                                   gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "ACL", "AssocDelete 请求为空", "", peer);
        return;
    }
    uint8_t num = data[0];
    if (num < 1 || len != (size_t)1 + (size_t)num * 4) {
        char detail[48];
        snprintf(detail, sizeof(detail), "NUM %u，长度 %u", (unsigned)num, (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "ACL", "AssocDelete 请求格式错误", detail, peer);
        return;
    }
    if (!session_can_configure(session)) {
        gb_server_log(server, GB_LOG_WARNING, "ACL", "无 ALL 权限的会话执行 AssocDelete，拒绝", "", peer);
        gb_buf response;
        gb_buf_init(&response);
        gb_buf_append_byte(&response, num);
        for (size_t i = 0; i < num; i++) {
            gb_buf_append(&response, data + 1 + i * 4, 4);
            gb_buf_append_byte(&response, 1);
        }
        (void)gb_server_send_response(server, GB_OP_ASSOC_DELETE_RSP, response.data, response.len,
                                      reply_did, peer, session);
        gb_buf_free(&response);
        return;
    }

    uint8_t deleted_ids[255][4];
    size_t deleted_count = 0;
    gb_buf response;
    gb_buf_init(&response);
    gb_buf_append_byte(&response, num);
    for (size_t i = 0; i < num; i++) {
        const uint8_t *id = data + 1 + i * 4;
        size_t found = server->acl_count;
        for (size_t k = 0; k < server->acl_count; k++) {
            if (memcmp(server->acl[k].ltk_id, id, 4) == 0) { found = k; break; }
        }
        uint8_t code = 1;
        if (found < server->acl_count) {
            if (found + 1 < server->acl_count) {
                memmove(&server->acl[found], &server->acl[found + 1],
                        (server->acl_count - found - 1) * sizeof(server->acl[0]));
            }
            server->acl_count--;
            memset(&server->acl[server->acl_count], 0, sizeof(server->acl[0]));
            memcpy(deleted_ids[deleted_count++], id, 4);
            code = 0;
        }
        gb_buf_append(&response, id, 4);
        gb_buf_append_byte(&response, code);
    }
    if (deleted_count > 0) gb_server_persist_acl(server);

    (void)gb_server_send_response(server, GB_OP_ASSOC_DELETE_RSP, response.data, response.len,
                                  reply_did, peer, session);
    char detail[48];
    snprintf(detail, sizeof(detail), "成功 %u/%u", (unsigned)deleted_count, (unsigned)num);
    gb_server_log(server, GB_LOG_INFO, "ACL", "处理关联记录删除请求", detail, peer);
    gb_buf_free(&response);

    if (deleted_count > 0) {
        uint8_t deleting_unit_id[11];
        uint8_t deleting_unit_name[16];
        memcpy(deleting_unit_id, session->unit_id, 11);
        memcpy(deleting_unit_name, session->unit_name, 16);
        for (size_t d = 0; d < deleted_count; d++) {
            for (size_t s = 0; s < GB_SERVER_MAX_SESSIONS; s++) {
                gb_session_state *target = &server->sessions[s];
                if (!target->active || target->closed) continue;
                if (memcmp(target->ltk_id, deleted_ids[d], 4) != 0) continue;
                uint8_t notify[1 + 11 + 16];
                notify[0] = GB_OP_ASSOC_DELETE_NOTIFY;
                memcpy(notify + 1, deleting_unit_id, 11);
                memcpy(notify + 12, deleting_unit_name, 16);
                (void)gb_server_send_encrypted(server, target, notify, sizeof(notify), true);
                char hex[12];
                gb_hex_encode(deleted_ids[d], 4, hex, false);
                char reason[64];
                snprintf(reason, sizeof(reason), "关联记录已删除 LTK_ID %s", hex);
                gb_server_remove_session(server, target, reason);
            }
        }
        if (server->acl_count == 0) {
            gb_server_log(server, GB_LOG_WARNING, "ACL", "最后一条关联记录已删除，恢复出厂设置", "", NULL);
            gb_server_factory_reset(server, gb_platform_monotonic_ms(),
                                    server->config.association_window_initially_open);
        } else {
            gb_server_notify_state(server);
        }
    }
}

/* ------------------------------------------------------------------ */
/* ProductInfo (0x0D / 0x0E)                                           */
/* ------------------------------------------------------------------ */
void gb_server_handle_product_info_req(gb_server *server, const uint8_t *data,
                                       size_t len, const gb_did_context *reply_did,
                                       gb_peer *peer, gb_session_state *session)
{
    (void)data;
    (void)len;
    if (session && !session_can_read(session)) {
        gb_server_log(server, GB_LOG_WARNING, "产品信息", "无只读权限，拒绝产品信息查询", "", peer);
        uint8_t code = GB_INFO_UNAUTHORIZED;
        (void)gb_server_send_response(server, GB_OP_PRODUCT_INFO_RSP, &code, 1,
                                      reply_did, peer, session);
        return;
    }
    const gb_server_config *config = &server->config;
    if (config->model_id_len > 32) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)config->model_id_len);
        gb_server_log(server, GB_LOG_ERROR, "产品信息", "ModelID 长度超过 32 字节", detail, NULL);
        uint8_t code = GB_INFO_INTERNAL_ERROR;
        (void)gb_server_send_response(server, GB_OP_PRODUCT_INFO_RSP, &code, 1,
                                      reply_did, peer, session);
        return;
    }
    size_t query_len = strlen(config->product_info_query_id);
    if (query_len > 255) {
        gb_server_log(server, GB_LOG_ERROR, "产品信息", "ProductInfoQueryID 长度超过 255 字节", "", NULL);
        uint8_t code = GB_INFO_INTERNAL_ERROR;
        (void)gb_server_send_response(server, GB_OP_PRODUCT_INFO_RSP, &code, 1,
                                      reply_did, peer, session);
        return;
    }
    gb_buf response;
    gb_buf_init(&response);
    gb_buf_append_byte(&response, GB_INFO_SUCCESS);
    gb_buf_append_byte(&response, (uint8_t)config->model_id_len);
    gb_buf_append(&response, config->model_id, config->model_id_len);
    gb_buf_append(&response, config->category_code, 3);
    uint32_t heartbeat = config->heartbeat_period;
    uint8_t hb[4] = {
        (uint8_t)(heartbeat & 0xFFu), (uint8_t)((heartbeat >> 8) & 0xFFu),
        (uint8_t)((heartbeat >> 16) & 0xFFu), (uint8_t)((heartbeat >> 24) & 0xFFu)
    };
    gb_buf_append(&response, hb, 4);
    gb_buf_append_byte(&response, config->model_storage_type);
    gb_buf_append_byte(&response, config->feature);
    gb_buf_append_byte(&response, (uint8_t)query_len);
    gb_buf_append(&response, (const uint8_t *)config->product_info_query_id, query_len);

    char hex[68];
    gb_hex_encode(config->model_id, config->model_id_len, hex, false);
    gb_server_log(server, GB_LOG_INFO, "产品信息", "回复本地产品信息查询", hex, peer);
    (void)gb_server_send_response(server, GB_OP_PRODUCT_INFO_RSP, response.data, response.len,
                                  reply_did, peer, session);
    gb_buf_free(&response);
}

/* ------------------------------------------------------------------ */
/* Local model (0x0F / 0x10)                                           */
/* ------------------------------------------------------------------ */
static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void write_u32_le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void send_model_error(gb_server *server, uint8_t code,
                             const gb_did_context *reply_did, gb_peer *peer,
                             gb_session_state *session)
{
    (void)gb_server_send_response(server, GB_OP_LOCAL_MODEL_RSP, &code, 1,
                                  reply_did, peer, session);
}

void gb_server_handle_local_model_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer, gb_session_state *session)
{
    if (session && !session_can_read(session)) {
        gb_server_log(server, GB_LOG_WARNING, "物模型", "无只读权限，拒绝物模型查询", "", peer);
        send_model_error(server, GB_INFO_UNAUTHORIZED, reply_did, peer, session);
        return;
    }
    if (len < 8) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "物模型", "物模型查询缺少参数", detail, peer);
        send_model_error(server, GB_INFO_MISSING_PARAM, reply_did, peer, session);
        return;
    }
    uint32_t job_id = read_u32_le(data);
    uint32_t offset_u32 = read_u32_le(data + 4);
    if (job_id == 0) {
        gb_server_log(server, GB_LOG_WARNING, "物模型", "JobID 为 0，拒绝", "", peer);
        send_model_error(server, GB_INFO_MISSING_PARAM, reply_did, peer, session);
        return;
    }
    if (server->config.model_storage_type != 0 && server->config.model_storage_type != 3) {
        char detail[24];
        snprintf(detail, sizeof(detail), "%u", (unsigned)server->config.model_storage_type);
        gb_server_log(server, GB_LOG_WARNING, "物模型", "物模型存储形式不支持本地查询", detail, peer);
        send_model_error(server, GB_INFO_PROFILE_STORAGE_MISMATCH, reply_did, peer, session);
        return;
    }
    if (server->model_data_len == 0 || !server->model_data) {
        gb_server_log(server, GB_LOG_WARNING, "物模型", "本地物模型不存在", "", peer);
        send_model_error(server, GB_INFO_PROFILE_NOT_FOUND, reply_did, peer, session);
        return;
    }
    if (server->model_data_len > server->config.max_model_size) {
        char detail[64];
        snprintf(detail, sizeof(detail), "%u > %u", (unsigned)server->model_data_len,
                 (unsigned)server->config.max_model_size);
        gb_server_log(server, GB_LOG_ERROR, "物模型", "物模型超过大小上限", detail, NULL);
        send_model_error(server, GB_INFO_INTERNAL_ERROR, reply_did, peer, session);
        return;
    }
    size_t total = server->model_data_len;
    if ((uint64_t)offset_u32 >= (uint64_t)total) {
        char detail[64];
        snprintf(detail, sizeof(detail), "Offset %u，TotalSize %u",
                 (unsigned)offset_u32, (unsigned)total);
        gb_server_log(server, GB_LOG_WARNING, "物模型", "Offset 超出物模型范围", detail, peer);
        send_model_error(server, GB_INFO_PROFILE_OFFSET_ERROR, reply_did, peer, session);
        return;
    }

    gb_peer_context *ctx = gb_server_peer_context(server, peer);
    if (!ctx) {
        send_model_error(server, GB_INFO_INTERNAL_ERROR, reply_did, peer, session);
        return;
    }
    uint32_t offset = offset_u32;
    if (offset == 0) {
        ctx->has_model_transfer = true;
        ctx->model_job_id = job_id;
        gb_sha256(server->model_data, total, ctx->model_sha);
        ctx->model_sent_count = 0;
    } else {
        if (!ctx->has_model_transfer) {
            char detail[40];
            snprintf(detail, sizeof(detail), "Offset %u", (unsigned)offset);
            gb_server_log(server, GB_LOG_WARNING, "物模型", "无进行中的传输，Offset 非 0", detail, peer);
            send_model_error(server, GB_INFO_PROFILE_OFFSET_ERROR, reply_did, peer, session);
            return;
        }
        if (ctx->model_job_id != job_id) {
            gb_server_log(server, GB_LOG_WARNING, "物模型", "续传 JobID 与当前传输不一致", "", peer);
            send_model_error(server, GB_INFO_PROFILE_OFFSET_ERROR, reply_did, peer, session);
            return;
        }
        bool valid_offset = false;
        for (size_t i = 0; i < ctx->model_sent_count; i++) {
            if (ctx->model_sent_offsets[i] == offset) { valid_offset = true; break; }
        }
        if (!valid_offset) {
            char detail[40];
            snprintf(detail, sizeof(detail), "Offset %u", (unsigned)offset);
            gb_server_log(server, GB_LOG_WARNING, "物模型", "Offset 不是已发送分段起点", detail, peer);
            send_model_error(server, GB_INFO_PROFILE_OFFSET_ERROR, reply_did, peer, session);
            return;
        }
    }

    size_t peer_limit = ctx->transport.peer_max_rx_buf;
    if (peer_limit == 0) peer_limit = 8192;
    if (peer_limit > 65535) peer_limit = 65535;
    size_t did_overhead = (reply_did->has_src ? 11u : 0u) + (reply_did->has_dst ? 11u : 0u);
    size_t session_overhead = (session ? 15u : 1u) + did_overhead;

    uint32_t current = offset;
    while ((size_t)current < total) {
        bool is_first = current == 0;
        size_t business_overhead = 2u + (is_first ? 33u : 0u) + 14u;
        size_t reserved = session_overhead + business_overhead;
        size_t max_data = peer_limit > reserved ? peer_limit - reserved : 1u;
        size_t remaining = total - (size_t)current;
        size_t seg_len = remaining < max_data ? remaining : max_data;

        gb_buf body;
        gb_buf_init(&body);
        gb_buf_append_byte(&body, GB_INFO_SUCCESS);
        if (is_first) {
            gb_buf_append_byte(&body, server->config.model_storage_type);
            gb_buf_append(&body, ctx->model_sha, 32);
        }
        uint8_t le[4];
        write_u32_le(le, job_id); gb_buf_append(&body, le, 4);
        write_u32_le(le, (uint32_t)total); gb_buf_append(&body, le, 4);
        write_u32_le(le, current); gb_buf_append(&body, le, 4);
        uint8_t segle[2] = { (uint8_t)(seg_len & 0xFFu), (uint8_t)((seg_len >> 8) & 0xFFu) };
        gb_buf_append(&body, segle, 2);
        gb_buf_append(&body, server->model_data + current, seg_len);

        bool sent = gb_server_send_response(server, GB_OP_LOCAL_MODEL_RSP, body.data, body.len,
                                            reply_did, peer, session);
        gb_buf_free(&body);
        if (!sent) {
            char detail[40];
            snprintf(detail, sizeof(detail), "Offset %u", (unsigned)current);
            gb_server_log(server, GB_LOG_ERROR, "物模型", "物模型分段发送失败", detail, peer);
            break;
        }
        if (ctx->model_sent_count >= ctx->model_sent_cap) {
            size_t new_cap = ctx->model_sent_cap == 0 ? 16 : ctx->model_sent_cap * 2;
            uint32_t *grown = (uint32_t *)realloc(ctx->model_sent_offsets,
                                                  new_cap * sizeof(uint32_t));
            if (grown) {
                ctx->model_sent_offsets = grown;
                ctx->model_sent_cap = new_cap;
            }
        }
        if (ctx->model_sent_count < ctx->model_sent_cap)
            ctx->model_sent_offsets[ctx->model_sent_count++] = current;
        current += (uint32_t)seg_len;
    }
    char detail[96];
    snprintf(detail, sizeof(detail), "JobID %u，起始 Offset %u，TotalSize %u，已发送至 %u",
             (unsigned)job_id, (unsigned)offset, (unsigned)total, (unsigned)current);
    gb_server_log(server, GB_LOG_INFO, "物模型", "发送物模型分段", detail, peer);
}

/* ------------------------------------------------------------------ */
/* Property read (0x58 / 0x59)                                         */
/* ------------------------------------------------------------------ */
static void append_read_failure(gb_buf *entries, uint16_t tag, uint16_t feedback,
                                int *failure_count)
{
    if (gb_server_encode_failure_tlv(entries, tag, feedback)) (*failure_count)++;
}

static void append_read_property(gb_server *server, const gb_runtime_property *prop,
                                 gb_buf *entries, int *success_count, int *failure_count)
{
    uint16_t tag = (uint16_t)(((uint16_t)prop->service_iid << 8) | prop->iid);
    const gb_value *value = gb_server_property_value(server, prop);
    gb_buf wire;
    gb_buf_init(&wire);
    bool ok = value && gb_server_encode_value_wire(prop, value, &wire) &&
              gb_server_encode_business_tlv(entries, tag, wire.data, wire.len);
    gb_buf_free(&wire);
    if (!ok) {
        append_read_failure(entries, tag, GB_FEEDBACK_FORMAT_ERROR, failure_count);
        return;
    }
    (*success_count)++;
}

void gb_server_handle_property_read(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "属性读请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    const uint8_t *body = data + 1;
    size_t body_len = len - 1;
    if (body_len % 2 != 0) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)body_len);
        gb_server_log(server, GB_LOG_WARNING, "业务", "属性读请求标签长度非法", detail, peer);
        uint8_t response[2] = { txid, GB_RET_FAILURE };
        (void)gb_server_send_response(server, GB_OP_PROPERTY_READ_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    size_t tag_count = body_len / 2;
    gb_buf entries;
    gb_buf_init(&entries);
    int success_count = 0;
    int failure_count = 0;
    bool can_read = session_can_read(session);
    const gb_runtime_model *def = server->model_def;

    for (size_t i = 0; i < tag_count; i++) {
        uint16_t tag = (uint16_t)(((uint16_t)body[i * 2] << 8) | body[i * 2 + 1]);
        uint8_t cid = (uint8_t)(tag >> 8);
        uint8_t pid = (uint8_t)(tag & 0xFFu);
        if (!can_read) {
            uint16_t failure_tag;
            if (tag == 0x0000) failure_tag = 0x0000;
            else if (pid == 0) failure_tag = (uint16_t)((uint16_t)cid << 8);
            else failure_tag = tag;
            append_read_failure(&entries, failure_tag, GB_FEEDBACK_UNAUTHORIZED, &failure_count);
            continue;
        }
        if (cid == 0 && pid == 0) {
            size_t count = gb_runtime_property_count(def);
            if (count == 0) {
                append_read_failure(&entries, 0x0000, GB_FEEDBACK_PROPERTY_NOT_FOUND, &failure_count);
            } else {
                for (size_t k = 0; k < count; k++) {
                    const gb_runtime_property *prop = gb_runtime_property_at(def, k);
                    uint16_t prop_tag = (uint16_t)(((uint16_t)prop->service_iid << 8) | prop->iid);
                    if (property_readable(prop)) {
                        append_read_property(server, prop, &entries, &success_count, &failure_count);
                    } else {
                        append_read_failure(&entries, prop_tag, GB_FEEDBACK_PROPERTY_NOT_READABLE,
                                            &failure_count);
                    }
                }
            }
        } else if (pid == 0) {
            const gb_runtime_service *service = gb_runtime_find_service(def, cid);
            uint16_t failure_tag = (uint16_t)((uint16_t)cid << 8);
            if (!service) {
                append_read_failure(&entries, failure_tag, GB_FEEDBACK_PROPERTY_NOT_FOUND,
                                    &failure_count);
                continue;
            }
            size_t count = gb_runtime_property_count(def);
            size_t matched = 0;
            for (size_t k = 0; k < count; k++) {
                const gb_runtime_property *prop = gb_runtime_property_at(def, k);
                if (prop->service_iid != cid) continue;
                matched++;
                if (property_readable(prop)) {
                    append_read_property(server, prop, &entries, &success_count, &failure_count);
                } else {
                    uint16_t prop_tag = (uint16_t)(((uint16_t)cid << 8) | prop->iid);
                    append_read_failure(&entries, prop_tag, GB_FEEDBACK_PROPERTY_NOT_READABLE,
                                        &failure_count);
                }
            }
            if (matched == 0)
                append_read_failure(&entries, failure_tag, GB_FEEDBACK_PROPERTY_NOT_FOUND,
                                    &failure_count);
        } else {
            const gb_runtime_property *prop = gb_runtime_find_property(def, cid, pid);
            if (!prop) {
                append_read_failure(&entries, tag, GB_FEEDBACK_PROPERTY_NOT_FOUND, &failure_count);
                continue;
            }
            if (!property_readable(prop)) {
                append_read_failure(&entries, tag, GB_FEEDBACK_PROPERTY_NOT_READABLE,
                                    &failure_count);
                continue;
            }
            append_read_property(server, prop, &entries, &success_count, &failure_count);
        }
    }

    uint8_t ret;
    if (failure_count == 0) ret = GB_RET_SUCCESS;
    else if (success_count == 0) ret = GB_RET_FAILURE;
    else ret = GB_RET_PARTIAL_SUCCESS;

    gb_buf response;
    gb_buf_init(&response);
    gb_buf_append_byte(&response, txid);
    gb_buf_append_byte(&response, ret);
    gb_buf_append(&response, entries.data, entries.len);
    char detail[96];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u，成功 %d，失败 %d",
             (unsigned)txid, (unsigned)ret, success_count, failure_count);
    gb_server_log(server, GB_LOG_INFO, "业务", "回复属性读请求", detail, peer);
    (void)gb_server_send_response(server, GB_OP_PROPERTY_READ_RSP, response.data, response.len,
                                  reply_did, peer, session);
    gb_buf_free(&response);
    gb_buf_free(&entries);
}

/* ------------------------------------------------------------------ */
/* Property write (0x5A / 0x5B / 0x5C)                                 */
/* ------------------------------------------------------------------ */
static uint8_t timed_validation_failure(const gb_server *server, uint32_t valid_time)
{
    uint64_t now = gb_platform_monotonic_ms();
    uint32_t current = 0;
    if (!gb_server_current_utc(server, now, &current))
        return GB_RET_TIME_NOT_SYNCHRONIZED;
    if (current > valid_time)
        return GB_RET_VALID_TIME_EXPIRED;
    if (!server->config.supports_timed_validation)
        return GB_RET_TIMED_VALIDATION_UNSUPPORTED;
    return 0;
}

static void process_property_write(gb_server *server, uint8_t txid,
                                   const uint8_t *entries_data, size_t entries_len,
                                   const gb_did_context *reply_did, gb_peer *peer,
                                   gb_session_state *session)
{
    if (!session) return;
    gb_tlv_list items;
    gb_tlv_list_init(&items);
    if (!gb_tlv_decode(entries_data, entries_len, &items)) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "属性写 TLV 解码失败", "", peer);
        gb_tlv_list_free(&items);
        uint8_t response[2] = { txid, GB_RET_FAILURE };
        (void)gb_server_send_response(server, GB_OP_PROPERTY_WRITE_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    if (items.count == 0) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "属性写请求没有属性项", "", peer);
        gb_tlv_list_free(&items);
        uint8_t response[2] = { txid, GB_RET_FAILURE };
        (void)gb_server_send_response(server, GB_OP_PROPERTY_WRITE_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    if (!session_can_control(session)) {
        gb_buf failure_entries;
        gb_buf_init(&failure_entries);
        for (size_t i = 0; i < items.count; i++)
            (void)gb_server_encode_failure_tlv(&failure_entries, items.items[i].tag,
                                               GB_FEEDBACK_UNAUTHORIZED);
        gb_buf response;
        gb_buf_init(&response);
        gb_buf_append_byte(&response, txid);
        gb_buf_append_byte(&response, GB_RET_FAILURE);
        gb_buf_append(&response, failure_entries.data, failure_entries.len);
        char detail[32];
        snprintf(detail, sizeof(detail), "TxID %u", (unsigned)txid);
        gb_server_log(server, GB_LOG_WARNING, "业务", "无控制权限，拒绝属性写请求", detail, peer);
        (void)gb_server_send_response(server, GB_OP_PROPERTY_WRITE_RSP, response.data,
                                      response.len, reply_did, peer, session);
        gb_buf_free(&response);
        gb_buf_free(&failure_entries);
        gb_tlv_list_free(&items);
        return;
    }

    gb_buf failure_entries;
    gb_buf_init(&failure_entries);
    int success_count = 0;
    int failure_count = 0;
    const gb_runtime_property **changed = (const gb_runtime_property **)calloc(
        items.count, sizeof(const gb_runtime_property *));
    size_t changed_count = 0;

    for (size_t i = 0; i < items.count; i++) {
        const gb_tlv_item *item = &items.items[i];
        uint8_t cid = (uint8_t)(item->tag >> 8);
        uint8_t pid = (uint8_t)(item->tag & 0xFFu);
        const gb_runtime_property *prop = gb_runtime_find_property(server->model_def, cid, pid);
        if (!prop) {
            if (gb_server_encode_failure_tlv(&failure_entries, item->tag,
                                             GB_FEEDBACK_PROPERTY_NOT_FOUND)) failure_count++;
            continue;
        }
        if (!property_writable(prop)) {
            if (gb_server_encode_failure_tlv(&failure_entries, item->tag,
                                             GB_FEEDBACK_PROPERTY_NOT_WRITABLE)) failure_count++;
            continue;
        }
        gb_value *value = NULL;
        uint16_t feedback = gb_runtime_decode_wire_strict(prop, item->value, item->length, &value);
        if (feedback != 0 || !value) {
            if (gb_server_encode_failure_tlv(&failure_entries, item->tag,
                                             feedback != 0 ? feedback : GB_FEEDBACK_FORMAT_ERROR))
                failure_count++;
            gb_value_free(value);
            continue;
        }
        if (server->property_setter) {
            uint16_t hook_feedback = server->property_setter(server->property_user,
                                                             cid, pid, value);
            if (hook_feedback != GB_FEEDBACK_SUCCESS) {
                if (gb_server_encode_failure_tlv(&failure_entries, item->tag,
                                                 hook_feedback)) failure_count++;
                gb_value_free(value);
                continue;
            }
        }
        bool set_ok = gb_runtime_set_property_value(&server->model, cid, pid, value, true);
        gb_value_free(value);
        if (!set_ok) {
            if (gb_server_encode_failure_tlv(&failure_entries, item->tag,
                                             GB_FEEDBACK_VALUE_OUT_OF_RANGE)) failure_count++;
            continue;
        }
        success_count++;
        if (changed && changed_count < items.count) changed[changed_count++] = prop;
    }

    uint8_t ret;
    if (failure_count == 0) ret = GB_RET_SUCCESS;
    else if (success_count == 0) ret = GB_RET_FAILURE;
    else ret = GB_RET_PARTIAL_SUCCESS;

    gb_buf response;
    gb_buf_init(&response);
    gb_buf_append_byte(&response, txid);
    gb_buf_append_byte(&response, ret);
    if (failure_count > 0) gb_buf_append(&response, failure_entries.data, failure_entries.len);
    char detail[96];
    snprintf(detail, sizeof(detail), "TxID %u，RetCode %u，成功 %d，失败 %d",
             (unsigned)txid, (unsigned)ret, success_count, failure_count);
    gb_server_log(server, GB_LOG_INFO, "业务", "回复属性写请求", detail, peer);
    (void)gb_server_send_response(server, GB_OP_PROPERTY_WRITE_RSP, response.data, response.len,
                                  reply_did, peer, session);
    gb_buf_free(&response);
    gb_buf_free(&failure_entries);

    if (server->config.auto_report_changes) {
        for (size_t i = 0; i < changed_count; i++) {
            if (changed[i]->access & GB_ACCESS_NOTIFY)
                gb_server_report_property_internal(server, changed[i]);
        }
    }
    if (success_count > 0) gb_server_notify_state(server);
    free(changed);
    gb_tlv_list_free(&items);
}

void gb_server_handle_property_write(gb_server *server, const uint8_t *data,
                                     size_t len, const gb_did_context *reply_did,
                                     gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "属性写请求缺少 TxID", "", peer);
        return;
    }
    process_property_write(server, data[0], data + 1, len - 1, reply_did, peer, session);
}

void gb_server_handle_timed_property_write(gb_server *server, const uint8_t *data,
                                           size_t len, const gb_did_context *reply_did,
                                           gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "定时属性写请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    if (len - 1 < 4) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "业务", "定时属性写请求缺少 Validtime", detail, peer);
        uint8_t response[2] = { txid, GB_RET_FAILURE };
        (void)gb_server_send_response(server, GB_OP_PROPERTY_WRITE_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    uint32_t valid_time = read_u32_le(data + 1);
    uint8_t failure = timed_validation_failure(server, valid_time);
    if (failure != 0) {
        char detail[64];
        snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid, (unsigned)failure);
        gb_server_log(server, GB_LOG_WARNING, "业务", "定时属性写校验失败", detail, peer);
        uint8_t response[2] = { txid, failure };
        (void)gb_server_send_response(server, GB_OP_PROPERTY_WRITE_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    process_property_write(server, txid, data + 5, len - 5, reply_did, peer, session);
}

/* ------------------------------------------------------------------ */
/* Action invoke (0x5D / 0x5E / 0x5F)                                  */
/* ------------------------------------------------------------------ */
static void send_action_failure(gb_server *server, uint8_t txid, uint8_t cid,
                                uint8_t aid, uint16_t feedback,
                                const gb_did_context *reply_did, gb_peer *peer,
                                gb_session_state *session)
{
    uint8_t response[7];
    response[0] = txid;
    response[1] = GB_RET_FAILURE;
    response[2] = cid;
    response[3] = aid;
    response[4] = 0x00;
    response[5] = (uint8_t)(feedback & 0xFFu);
    response[6] = (uint8_t)((feedback >> 8) & 0xFFu);
    (void)gb_server_send_response(server, GB_OP_ACTION_INVOKE_RSP, response, sizeof(response),
                                  reply_did, peer, session);
}

static const gb_tlv_item *find_nested_item(const gb_tlv_list *list, uint8_t tag)
{
    for (size_t i = 0; i < list->count; i++)
        if (list->items[i].tag == tag) return &list->items[i];
    return NULL;
}

static void process_action_invoke(gb_server *server, uint8_t txid,
                                  const uint8_t *payload, size_t payload_len,
                                  const gb_did_context *reply_did, gb_peer *peer,
                                  gb_session_state *session)
{
    if (!session) return;
    if (payload_len < 2) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)payload_len);
        gb_server_log(server, GB_LOG_WARNING, "业务", "方法调用请求缺少 CIDAID", detail, peer);
        return;
    }
    uint8_t cid = payload[0];
    uint8_t aid = payload[1];
    const uint8_t *rest = payload + 2;
    size_t rest_len = payload_len - 2;
    size_t offset = 0;
    uint16_t value_len = 0;
    if (!gb_var_length_decode(rest, rest_len, &offset, &value_len) ||
        (size_t)value_len > rest_len - offset || offset + value_len != rest_len) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "方法调用请求格式错误", "", peer);
        send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                            reply_did, peer, session);
        return;
    }
    const uint8_t *value_data = rest + offset;
    const gb_runtime_model *def = server->model_def;
    const gb_runtime_action *action = gb_runtime_find_action(def, cid, aid);
    if (!action) {
        char detail[32];
        snprintf(detail, sizeof(detail), "CID=%u AID=%u", (unsigned)cid, (unsigned)aid);
        gb_server_log(server, GB_LOG_WARNING, "业务", "方法不存在", detail, peer);
        send_action_failure(server, txid, cid, aid, GB_FEEDBACK_ACTION_NOT_FOUND,
                            reply_did, peer, session);
        return;
    }
    if (!session_can_control(session)) {
        char detail[32];
        snprintf(detail, sizeof(detail), "CID=%u AID=%u", (unsigned)cid, (unsigned)aid);
        gb_server_log(server, GB_LOG_WARNING, "业务", "无控制权限，拒绝方法调用", detail, peer);
        send_action_failure(server, txid, cid, aid, GB_FEEDBACK_UNAUTHORIZED,
                            reply_did, peer, session);
        return;
    }
    const gb_runtime_service *service = gb_runtime_find_service(def, cid);

    gb_tlv_list nested;
    gb_tlv_list_init(&nested);
    if (value_len > 0 && !gb_nested_tlv_decode(value_data, value_len, &nested)) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "方法入参 TLV 解码失败", "", peer);
        gb_tlv_list_free(&nested);
        send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                            reply_did, peer, session);
        return;
    }
    for (size_t i = 0; i < nested.count; i++) {
        for (size_t k = 0; k < i; k++) {
            if (nested.items[k].tag == nested.items[i].tag) {
                gb_server_log(server, GB_LOG_WARNING, "业务", "方法入参 PID 重复", "", peer);
                gb_tlv_list_free(&nested);
                send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                                    reply_did, peer, session);
                return;
            }
        }
    }

    size_t input_count = action->input_count;
    const gb_runtime_property **input_props = NULL;
    gb_value **decoded_inputs = NULL;
    const gb_value **input_ptrs = NULL;
    if (input_count > 0) {
        input_props = (const gb_runtime_property **)calloc(input_count, sizeof(*input_props));
        decoded_inputs = (gb_value **)calloc(input_count, sizeof(*decoded_inputs));
        input_ptrs = (const gb_value **)calloc(input_count, sizeof(*input_ptrs));
        if (!input_props || !decoded_inputs || !input_ptrs) {
            free(input_props); free(decoded_inputs); free(input_ptrs);
            gb_tlv_list_free(&nested);
            send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                                reply_did, peer, session);
            return;
        }
    }

    uint16_t failure_feedback = 0;
    for (size_t i = 0; i < input_count && failure_feedback == 0; i++) {
        const gb_runtime_property *prop = service
            ? gb_runtime_service_property_for_urn(service, action->input[i].type_urn) : NULL;
        if (!prop) {
            gb_server_log(server, GB_LOG_ERROR, "业务", "方法入参定义缺失",
                          action->input[i].type_urn ? action->input[i].type_urn : "", peer);
            failure_feedback = GB_FEEDBACK_FORMAT_ERROR;
            break;
        }
        input_props[i] = prop;
        uint8_t pid = prop->iid;
        const gb_tlv_item *raw = find_nested_item(&nested, pid);
        if (!raw) {
            char detail[32];
            snprintf(detail, sizeof(detail), "PID %u", (unsigned)pid);
            gb_server_log(server, GB_LOG_WARNING, "业务", "方法缺少入参", detail, peer);
            failure_feedback = GB_FEEDBACK_FORMAT_ERROR;
            break;
        }
        uint16_t feedback = gb_runtime_decode_wire_strict(prop, raw->value, raw->length,
                                                        &decoded_inputs[i]);
        if (feedback != 0 || !decoded_inputs[i]) {
            failure_feedback = feedback != 0 ? feedback : GB_FEEDBACK_FORMAT_ERROR;
            break;
        }
        input_ptrs[i] = decoded_inputs[i];
    }
    if (failure_feedback == 0) {
        for (size_t i = 0; i < nested.count; i++) {
            bool declared = false;
            for (size_t k = 0; k < input_count; k++) {
                if (input_props[k] && input_props[k]->iid == nested.items[i].tag) {
                    declared = true;
                    break;
                }
            }
            if (!declared) {
                char detail[32];
                snprintf(detail, sizeof(detail), "PID %u", (unsigned)nested.items[i].tag);
                gb_server_log(server, GB_LOG_WARNING, "业务", "方法包含未声明入参", detail, peer);
                failure_feedback = GB_FEEDBACK_FORMAT_ERROR;
                break;
            }
        }
    }
    if (failure_feedback != 0) {
        for (size_t i = 0; i < input_count; i++) gb_value_free(decoded_inputs[i]);
        free(input_props); free(decoded_inputs); free(input_ptrs);
        gb_tlv_list_free(&nested);
        send_action_failure(server, txid, cid, aid, failure_feedback,
                            reply_did, peer, session);
        return;
    }

    size_t output_count = action->output_count;
    gb_value **handler_outputs = NULL;
    if (output_count > 0) {
        handler_outputs = (gb_value **)calloc(output_count, sizeof(*handler_outputs));
        if (!handler_outputs) {
            for (size_t i = 0; i < input_count; i++) gb_value_free(decoded_inputs[i]);
            free(input_props); free(decoded_inputs); free(input_ptrs);
            gb_tlv_list_free(&nested);
            send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                                reply_did, peer, session);
            return;
        }
    }

    const gb_action_handler *handler = NULL;
    for (size_t i = 0; i < GB_SERVER_MAX_ACTION_HANDLERS; i++) {
        if (server->handlers[i].in_use && server->handlers[i].service_iid == cid &&
            server->handlers[i].action_iid == aid) {
            handler = &server->handlers[i];
            break;
        }
    }
    if (handler && handler->fn) {
        uint16_t code = handler->fn(handler->user, cid, aid, input_ptrs, input_count,
                                    handler_outputs, output_count);
        if (code != GB_FEEDBACK_SUCCESS) {
            char detail[48];
            snprintf(detail, sizeof(detail), "CID=%u AID=%u，反馈 %u",
                     (unsigned)cid, (unsigned)aid, (unsigned)code);
            gb_server_log(server, GB_LOG_WARNING, "业务", "方法执行失败", detail, peer);
            for (size_t i = 0; i < output_count; i++) gb_value_free(handler_outputs[i]);
            free(handler_outputs);
            for (size_t i = 0; i < input_count; i++) gb_value_free(decoded_inputs[i]);
            free(input_props); free(decoded_inputs); free(input_ptrs);
            gb_tlv_list_free(&nested);
            send_action_failure(server, txid, cid, aid, code, reply_did, peer, session);
            return;
        }
    }

    gb_buf nested_outputs;
    gb_buf_init(&nested_outputs);
    bool output_error = false;
    for (size_t i = 0; i < output_count && !output_error; i++) {
        const gb_runtime_property *prop = service
            ? gb_runtime_service_property_for_urn(service, action->output[i].type_urn) : NULL;
        if (!prop) {
            gb_server_log(server, GB_LOG_ERROR, "业务", "方法出参定义缺失",
                          action->output[i].type_urn ? action->output[i].type_urn : "", peer);
            output_error = true;
            break;
        }
        uint8_t pid = prop->iid;
        const gb_value *value = NULL;
        gb_value *owned = NULL;
        if (handler_outputs && handler_outputs[i]) {
            value = handler_outputs[i];
        } else {
            value = gb_server_property_value(server, prop);
            if (!value) {
                owned = gb_runtime_default_value(prop);
                value = owned;
            }
        }
        gb_buf wire;
        gb_buf_init(&wire);
        bool ok = value && gb_server_encode_value_wire(prop, value, &wire);
        gb_value_free(owned);
        if (!ok) {
            char detail[32];
            snprintf(detail, sizeof(detail), "PID %u", (unsigned)pid);
            gb_server_log(server, GB_LOG_WARNING, "业务", "方法出参编码失败", detail, peer);
            gb_buf_free(&wire);
            output_error = true;
            break;
        }
        uint8_t length[3];
        size_t length_len = 0;
        if (!gb_var_length_encode((uint16_t)wire.len, length, &length_len)) {
            gb_buf_free(&wire);
            output_error = true;
            break;
        }
        gb_buf_append_byte(&nested_outputs, pid);
        gb_buf_append(&nested_outputs, length, length_len);
        gb_buf_append(&nested_outputs, wire.data, wire.len);
        gb_buf_free(&wire);
    }

    for (size_t i = 0; i < output_count; i++) gb_value_free(handler_outputs[i]);
    free(handler_outputs);
    for (size_t i = 0; i < input_count; i++) gb_value_free(decoded_inputs[i]);
    free(input_props); free(decoded_inputs); free(input_ptrs);
    gb_tlv_list_free(&nested);

    if (output_error) {
        gb_buf_free(&nested_outputs);
        send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                            reply_did, peer, session);
        return;
    }

    gb_buf response;
    gb_buf_init(&response);
    gb_buf_append_byte(&response, txid);
    gb_buf_append_byte(&response, GB_RET_SUCCESS);
    gb_buf_append_byte(&response, cid);
    gb_buf_append_byte(&response, aid);
    if (output_count == 0) {
        gb_buf_append_byte(&response, 0x00);
        gb_buf_append_byte(&response, 0x00);
        gb_buf_append_byte(&response, 0x00);
        gb_server_log(server, GB_LOG_INFO, "业务", "回复方法调用成功（无出参）", "", peer);
    } else {
        uint8_t length[3];
        size_t length_len = 0;
        if (nested_outputs.len > 0xFFFFu ||
            !gb_var_length_encode((uint16_t)nested_outputs.len, length, &length_len)) {
            gb_buf_free(&response);
            gb_buf_free(&nested_outputs);
            send_action_failure(server, txid, cid, aid, GB_FEEDBACK_FORMAT_ERROR,
                                reply_did, peer, session);
            return;
        }
        gb_buf_append(&response, length, length_len);
        gb_buf_append(&response, nested_outputs.data, nested_outputs.len);
        char detail[32];
        snprintf(detail, sizeof(detail), "CID=%u AID=%u", (unsigned)cid, (unsigned)aid);
        gb_server_log(server, GB_LOG_INFO, "业务", "回复方法调用成功", detail, peer);
    }
    (void)gb_server_send_response(server, GB_OP_ACTION_INVOKE_RSP, response.data, response.len,
                                  reply_did, peer, session);
    gb_buf_free(&response);
    gb_buf_free(&nested_outputs);
}

void gb_server_handle_action_invoke(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "方法调用请求缺少 TxID", "", peer);
        return;
    }
    process_action_invoke(server, data[0], data + 1, len - 1, reply_did, peer, session);
}

void gb_server_handle_timed_action_invoke(gb_server *server, const uint8_t *data,
                                          size_t len, const gb_did_context *reply_did,
                                          gb_peer *peer, gb_session_state *session)
{
    if (!session) return;
    if (len < 1) {
        gb_server_log(server, GB_LOG_WARNING, "业务", "定时方法调用请求缺少 TxID", "", peer);
        return;
    }
    uint8_t txid = data[0];
    if (len - 1 < 4) {
        char detail[32];
        snprintf(detail, sizeof(detail), "长度 %u", (unsigned)len);
        gb_server_log(server, GB_LOG_WARNING, "业务", "定时方法调用请求缺少 Validtime", detail, peer);
        uint8_t response[2] = { txid, GB_RET_FAILURE };
        (void)gb_server_send_response(server, GB_OP_ACTION_INVOKE_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    uint32_t valid_time = read_u32_le(data + 1);
    uint8_t failure = timed_validation_failure(server, valid_time);
    if (failure != 0) {
        char detail[64];
        snprintf(detail, sizeof(detail), "TxID %u，RetCode %u", (unsigned)txid, (unsigned)failure);
        gb_server_log(server, GB_LOG_WARNING, "业务", "定时方法调用校验失败", detail, peer);
        uint8_t response[2] = { txid, failure };
        (void)gb_server_send_response(server, GB_OP_ACTION_INVOKE_RSP, response, 2,
                                      reply_did, peer, session);
        return;
    }
    process_action_invoke(server, txid, data + 5, len - 5, reply_did, peer, session);
}
