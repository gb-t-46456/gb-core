#include "gbcore/stack/transport/gb_transport.h"
#include "gbcore/stack/platform/gb_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void gb_transport_flag_decode(uint8_t raw, gb_transport_flag *out)
{
    out->version = (uint8_t)(raw & 0x07u);
    out->is_extended = (raw & 0x08u) != 0;
    out->is_reliable = (raw & 0x10u) != 0;
    out->type = (uint8_t)((raw >> 5) & 0x03u);
    out->reserve = (uint8_t)((raw >> 7) & 0x01u);
}

uint8_t gb_transport_flag_encode(const gb_transport_flag *flag)
{
    return (uint8_t)((flag->version & 0x07u) |
                     (flag->is_extended ? 0x08u : 0u) |
                     (flag->is_reliable ? 0x10u : 0u) |
                     ((flag->type & 0x03u) << 5) |
                     ((flag->reserve & 0x01u) << 7));
}

void gb_transport_frame_init(gb_transport_frame *frame)
{
    memset(frame, 0, sizeof(*frame));
    gb_buf_init(&frame->payload);
}

void gb_transport_frame_free(gb_transport_frame *frame)
{
    gb_buf_free(&frame->payload);
    memset(frame, 0, sizeof(*frame));
}

static bool encode_params_option(const gb_transport_params *params, gb_buf *option)
{
    return gb_buf_append_byte(option, GB_TRANSPORT_OPTION_TRANS_PARAMS) &&
           gb_buf_append_byte(option, GB_TRANSPORT_TRANS_PARAMS_LEN) &&
           gb_buf_append_byte(option, params->tx_window) &&
           gb_buf_append_byte(option, (uint8_t)(params->max_rx_buf & 0xFFu)) &&
           gb_buf_append_byte(option, (uint8_t)(params->max_rx_buf >> 8)) &&
           gb_buf_append(option, params->sync_nonce, 4);
}

bool gb_transport_frame_encode(const gb_transport_frame *frame, gb_buf *out)
{
    if (!frame || !out) return false;
    if (frame->flag.version != 0 || frame->flag.reserve != 0) return false;
    if (frame->flag.is_reliable && !frame->has_seq) return false;
    gb_buf options;
    gb_buf_init(&options);
    if (frame->has_params && !encode_params_option(&frame->params, &options)) {
        gb_buf_free(&options);
        return false;
    }
    if (options.len > 0xFFFFu) { gb_buf_free(&options); return false; }
    size_t body_len = frame->payload.len + (frame->flag.is_extended ? 2 + options.len : 0);
    if (body_len > 0xFFFFu) { gb_buf_free(&options); return false; }
    bool ok = gb_buf_append_byte(out, gb_transport_flag_encode(&frame->flag));
    if (ok && frame->flag.is_reliable) ok = gb_buf_append_byte(out, frame->seq);
    if (ok) ok = gb_buf_append_u16_le(out, (uint16_t)body_len);
    if (ok && frame->flag.is_extended) {
        ok = gb_buf_append_u16_le(out, (uint16_t)options.len) &&
             gb_buf_append(out, options.data, options.len);
    }
    if (ok) ok = gb_buf_append(out, frame->payload.data, frame->payload.len);
    gb_buf_free(&options);
    return ok;
}

bool gb_transport_frame_decode(const uint8_t *data, size_t len, gb_transport_frame *out)
{
    if (!data || !out) return false;
    gb_transport_frame_init(out);
    size_t offset = 0;
    if (len < 1) goto fail;
    gb_transport_flag_decode(data[offset++], &out->flag);
    if (out->flag.version != 0 || out->flag.reserve != 0) goto fail;
    if (out->flag.is_reliable) {
        if (offset >= len) goto fail;
        out->has_seq = true;
        out->seq = data[offset++];
    }
    if (offset + 2 > len) goto fail;
    uint16_t length = (uint16_t)(data[offset] | ((uint16_t)data[offset + 1] << 8));
    offset += 2;
    if (len - offset != (size_t)length) goto fail;
    if (out->flag.is_extended) {
        if (offset + 2 > len) goto fail;
        uint16_t otl = (uint16_t)(data[offset] | ((uint16_t)data[offset + 1] << 8));
        offset += 2;
        if ((size_t)otl > len - offset) goto fail;
        size_t opt_end = offset + otl;
        size_t p = offset;
        while (p < opt_end) {
            if (p + 2 > opt_end) goto fail;
            uint8_t type = data[p++];
            uint8_t olen = data[p++];
            if (p + olen > opt_end) goto fail;
            if (type == GB_TRANSPORT_OPTION_TRANS_PARAMS && olen >= GB_TRANSPORT_TRANS_PARAMS_LEN) {
                out->has_params = true;
                out->params.tx_window = data[p];
                out->params.max_rx_buf = (uint16_t)(data[p + 1] | ((uint16_t)data[p + 2] << 8));
                memcpy(out->params.sync_nonce, data + p + 3, 4);
            }
            p += olen;
        }
        offset = opt_end;
    }
    if (!gb_buf_append(&out->payload, data + offset, len - offset)) goto fail;
    return true;
fail:
    gb_transport_frame_free(out);
    return false;
}

/* ------------------------------------------------------------------ */
/* Reliable transport                                                  */
/* ------------------------------------------------------------------ */
typedef struct reliable_record {
    uint8_t seq;
    uint8_t type;
    uint8_t *payload;
    size_t length;
} reliable_record;

void gb_reliable_config_default(gb_reliable_config *config)
{
    memset(config, 0, sizeof(*config));
    config->mss = GB_TRANSPORT_DEFAULT_MSS;
    config->tx_window = GB_TRANSPORT_DEFAULT_WINDOW;
    config->max_rx_buf = GB_TRANSPORT_DEFAULT_MAX_RX_BUF;
    config->initial_rto_ms = GB_TRANSPORT_DEFAULT_RTO_MS;
    config->max_rto_ms = GB_TRANSPORT_MAX_RTO_MS;
    config->max_retransmits = GB_TRANSPORT_MAX_RETRANSMITS;
    config->sync_timeout_ms = GB_TRANSPORT_DEFAULT_SYNC_TIMEOUT_MS;
    config->max_sync_retransmits = GB_TRANSPORT_MAX_SYNC_RETRANSMITS;
    config->delayed_ack_ms = GB_TRANSPORT_DELAYED_ACK_MS;
    config->reassembly_timeout_ms = GB_TRANSPORT_REASSEMBLY_TIMEOUT_MS;
}

static void records_clear(void *list, size_t *count, size_t *cap)
{
    reliable_record *records = (reliable_record *)list;
    for (size_t i = 0; i < *count; i++) free(records[i].payload);
    free(records);
    *count = 0;
    *cap = 0;
}

static bool records_push(void **list, size_t *count, size_t *cap, const reliable_record *record)
{
    reliable_record *records = (reliable_record *)*list;
    if (*count == *cap) {
        size_t new_cap = *cap ? *cap * 2 : 8;
        if (new_cap > 4096) return false;
        reliable_record *grown = (reliable_record *)realloc(records, new_cap * sizeof(*grown));
        if (!grown) return false;
        records = grown;
        *list = records;
        *cap = new_cap;
    }
    records[*count] = *record;
    (*count)++;
    return true;
}

static bool records_push_copy(void **list, size_t *count, size_t *cap,
                              uint8_t seq, uint8_t type,
                              const uint8_t *payload, size_t length)
{
    reliable_record record;
    record.seq = seq;
    record.type = type;
    record.length = length;
    record.payload = NULL;
    if (length > 0) {
        record.payload = (uint8_t *)malloc(length);
        if (!record.payload) return false;
        memcpy(record.payload, payload, length);
    }
    if (!records_push(list, count, cap, &record)) {
        free(record.payload);
        return false;
    }
    return true;
}

static void records_pop_front(void *list, size_t *count, size_t *cap, reliable_record *out)
{
    reliable_record *records = (reliable_record *)list;
    *out = records[0];
    if (*count > 1) memmove(records, records + 1, (*count - 1) * sizeof(*records));
    (*count)--;
    (void)cap;
}

bool gb_reliable_init(gb_reliable_transport *transport,
                      const gb_reliable_config *config, void *user,
                      gb_transport_send_fn send_raw,
                      gb_transport_message_fn on_message,
                      gb_transport_event_fn on_event)
{
    if (!transport) return false;
    memset(transport, 0, sizeof(*transport));
    if (config) transport->config = *config;
    else gb_reliable_config_default(&transport->config);
    if (transport->config.mss == 0) transport->config.mss = 1;
    transport->user = user;
    transport->send_raw = send_raw;
    transport->on_message = on_message;
    transport->on_event = on_event;
    transport->peer_window = transport->config.tx_window;
    transport->peer_max_rx_buf = transport->config.max_rx_buf;
    transport->last_ack_seq = 255;
    transport->current_rto_ms = transport->config.initial_rto_ms;
    gb_buf_init(&transport->reassembly);
    return true;
}

void gb_reliable_reset(gb_reliable_transport *transport)
{
    records_clear(transport->unacked, &transport->unacked_count, &transport->unacked_cap);
    transport->unacked = NULL;
    records_clear(transport->unsent, &transport->unsent_count, &transport->unsent_cap);
    transport->unsent = NULL;
    transport->tx_next = 0;
    transport->last_ack_seq = 255;
    transport->fast_retransmit_done = false;
    transport->retry_count = 0;
    transport->current_rto_ms = transport->config.initial_rto_ms;
    transport->has_retransmit_deadline = false;
    transport->rx_next = 0;
    transport->has_last_delivered_seq = false;
    transport->in_order_since_ack = 0;
    transport->has_delayed_ack_deadline = false;
    gb_buf_clear(&transport->reassembly);
    transport->has_reassembly = false;
    transport->in_discard_state = false;
}

void gb_reliable_free(gb_reliable_transport *transport)
{
    if (!transport) return;
    gb_reliable_reset(transport);
    gb_buf_free(&transport->reassembly);
    memset(transport, 0, sizeof(*transport));
}

void gb_reliable_local_params(const gb_reliable_transport *transport, gb_transport_params *out)
{
    out->tx_window = transport->config.tx_window;
    out->max_rx_buf = transport->config.max_rx_buf;
    memset(out->sync_nonce, 0, 4);
}

uint8_t gb_reliable_send_window(const gb_reliable_transport *transport)
{
    uint32_t mss = transport->config.mss ? transport->config.mss : 1;
    uint32_t by_buffer = (uint32_t)transport->peer_max_rx_buf / mss;
    if (by_buffer < 1) by_buffer = 1;
    if (by_buffer > GB_TRANSPORT_MAX_WINDOW) by_buffer = GB_TRANSPORT_MAX_WINDOW;
    return (uint8_t)by_buffer;
}

static void emit_frame(gb_reliable_transport *transport, const gb_transport_frame *frame)
{
    gb_buf encoded;
    gb_buf_init(&encoded);
    if (gb_transport_frame_encode(frame, &encoded) && transport->send_raw)
        transport->send_raw(transport->user, encoded.data, encoded.len);
    gb_buf_free(&encoded);
}

static void emit_reliable(gb_reliable_transport *transport, uint8_t type,
                          uint8_t seq, const uint8_t *payload, size_t length)
{
    gb_transport_frame frame;
    gb_transport_frame_init(&frame);
    frame.flag.is_reliable = true;
    frame.flag.type = type;
    frame.has_seq = true;
    frame.seq = seq;
    if (length > 0 && !gb_buf_append(&frame.payload, payload, length)) {
        gb_transport_frame_free(&frame);
        return;
    }
    emit_frame(transport, &frame);
    gb_transport_frame_free(&frame);
}

static void emit_sync_request(gb_reliable_transport *transport)
{
    gb_transport_frame frame;
    gb_transport_frame_init(&frame);
    frame.flag.is_reliable = false;
    frame.flag.type = GB_UNRELIABLE_FRAME_SYNC_REQUEST;
    emit_frame(transport, &frame);
    gb_transport_frame_free(&frame);
}

static void emit_sync_with_params(gb_reliable_transport *transport, uint8_t type,
                                  const uint8_t nonce[4])
{
    gb_transport_frame frame;
    gb_transport_frame_init(&frame);
    frame.flag.is_reliable = false;
    frame.flag.is_extended = true;
    frame.flag.type = type;
    frame.has_params = true;
    frame.params.tx_window = transport->config.tx_window;
    frame.params.max_rx_buf = transport->config.max_rx_buf;
    memcpy(frame.params.sync_nonce, nonce, 4);
    emit_frame(transport, &frame);
    gb_transport_frame_free(&frame);
}

static void report_event(gb_reliable_transport *transport, gb_transport_event_type event,
                         uint8_t result, const char *detail)
{
    if (transport->on_event) transport->on_event(transport->user, event, result, detail);
}

void gb_reliable_initiate_sync(gb_reliable_transport *transport, uint64_t now_ms)
{
    gb_platform_random(transport->pending_nonce, 4);
    transport->pending_sync = true;
    transport->pending_retries = 0;
    transport->pending_deadline = now_ms + transport->config.sync_timeout_ms;
    emit_sync_request(transport);
}

static void receive_sync_request(gb_reliable_transport *transport)
{
    gb_platform_random(transport->responder_nonce, 4);
    transport->has_responder_nonce = true;
    emit_sync_with_params(transport, GB_UNRELIABLE_FRAME_SYNC_RESPONSE,
                          transport->responder_nonce);
}

static void receive_sync_response(gb_reliable_transport *transport,
                                  const gb_transport_frame *frame, uint64_t now_ms)
{
    if (!frame->has_params || !transport->pending_sync) return;
    uint8_t nonce[4];
    memcpy(nonce, frame->params.sync_nonce, 4);
    transport->peer_window = frame->params.tx_window;
    transport->peer_max_rx_buf = frame->params.max_rx_buf;
    gb_reliable_reset(transport);
    transport->pending_sync = false;
    emit_sync_with_params(transport, GB_UNRELIABLE_FRAME_SYNC_CONFIRM, nonce);
    transport->is_synced = true;
    (void)now_ms;
    report_event(transport, GB_TRANSPORT_EVENT_SYNC_COMPLETED,
                 GB_TRANSPORT_RESULT_SYNC_DONE, NULL);
}

static void receive_sync_confirm(gb_reliable_transport *transport,
                                 const gb_transport_frame *frame, uint64_t now_ms)
{
    if (!frame->has_params || !transport->has_responder_nonce) return;
    if (memcmp(frame->params.sync_nonce, transport->responder_nonce, 4) != 0) return;
    transport->peer_window = frame->params.tx_window;
    transport->peer_max_rx_buf = frame->params.max_rx_buf;
    gb_reliable_reset(transport);
    transport->has_responder_nonce = false;
    transport->is_synced = true;
    (void)now_ms;
    report_event(transport, GB_TRANSPORT_EVENT_SYNC_COMPLETED,
                 GB_TRANSPORT_RESULT_SYNC_DONE, NULL);
}

static void drain_unsent(gb_reliable_transport *transport, uint64_t now_ms)
{
    if (!transport->is_synced) return;
    uint8_t window = gb_reliable_send_window(transport);
    bool sent_any = false;
    while (transport->unacked_count < window && transport->unsent_count > 0) {
        reliable_record out;
        records_pop_front(transport->unsent, &transport->unsent_count,
                          &transport->unsent_cap, &out);
        out.seq = transport->tx_next++;
        if (!records_push(&transport->unacked, &transport->unacked_count,
                          &transport->unacked_cap, &out)) {
            free(out.payload);
            report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                         GB_TRANSPORT_RESULT_RETRY_EXCEEDED, "out of memory");
            break;
        }
        emit_reliable(transport, out.type, out.seq, out.payload, out.length);
        sent_any = true;
    }
    if (sent_any && !transport->has_retransmit_deadline) {
        transport->has_retransmit_deadline = true;
        transport->retransmit_deadline = now_ms + transport->current_rto_ms;
    }
}

int gb_reliable_send(gb_reliable_transport *transport,
                     const uint8_t *message, size_t length, uint64_t now_ms)
{
    if (!transport->is_synced) return 1;
    size_t limit = transport->peer_max_rx_buf;
    if (limit > GB_TRANSPORT_MAX_MESSAGE_SIZE) limit = GB_TRANSPORT_MAX_MESSAGE_SIZE;
    if (length > limit) return 2;
    uint32_t mss = transport->config.mss ? transport->config.mss : 1;
    if (length <= mss) {
        if (!records_push_copy(&transport->unsent, &transport->unsent_count,
                               &transport->unsent_cap, 0, GB_RELIABLE_FRAME_END_OR_SINGLE,
                               message, length)) return 1;
    } else {
        size_t offset = 0;
        bool first = true;
        while (offset < length) {
            size_t end = offset + mss;
            if (end > length) end = length;
            bool last = end == length;
            uint8_t type;
            if (first && last) type = GB_RELIABLE_FRAME_END_OR_SINGLE;
            else if (first) type = GB_RELIABLE_FRAME_START;
            else if (last) type = GB_RELIABLE_FRAME_END_OR_SINGLE;
            else type = GB_RELIABLE_FRAME_MIDDLE;
            if (!records_push_copy(&transport->unsent, &transport->unsent_count,
                                   &transport->unsent_cap, 0, type,
                                   message + offset, end - offset)) {
                return 1;
            }
            offset = end;
            first = false;
        }
    }
    drain_unsent(transport, now_ms);
    return 0;
}

int gb_reliable_send_unreliable(gb_reliable_transport *transport,
                                const uint8_t *payload, size_t length)
{
    if (length > transport->config.mss) return 2;
    gb_transport_frame frame;
    gb_transport_frame_init(&frame);
    frame.flag.is_reliable = false;
    frame.flag.type = GB_UNRELIABLE_FRAME_DATA;
    if (length > 0 && !gb_buf_append(&frame.payload, payload, length)) {
        gb_transport_frame_free(&frame);
        return 1;
    }
    emit_frame(transport, &frame);
    gb_transport_frame_free(&frame);
    return 0;
}

static void send_ack(gb_reliable_transport *transport, uint8_t seq)
{
    transport->in_order_since_ack = 0;
    transport->has_delayed_ack_deadline = false;
    emit_reliable(transport, GB_RELIABLE_FRAME_ACK, seq, NULL, 0);
}

static void send_cumulative_ack(gb_reliable_transport *transport)
{
    if (transport->has_last_delivered_seq) send_ack(transport, transport->last_delivered_seq);
    else transport->has_delayed_ack_deadline = false;
}

static void deliver_reassemble(gb_reliable_transport *transport, uint8_t type,
                               const uint8_t *payload, size_t length, uint64_t now_ms)
{
    size_t limit = transport->config.max_rx_buf;
    if (type == GB_RELIABLE_FRAME_START) {
        if (length > limit) {
            transport->has_reassembly = false;
            gb_buf_clear(&transport->reassembly);
            transport->in_discard_state = true;
            report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                         GB_TRANSPORT_RESULT_EXCEED_MAX_SIZE, "first fragment exceeds MAX_RX_BUF");
            return;
        }
        gb_buf_clear(&transport->reassembly);
        if (!gb_buf_append(&transport->reassembly, payload, length)) return;
        transport->has_reassembly = true;
        transport->reassembly_started_at = now_ms;
    } else if (type == GB_RELIABLE_FRAME_MIDDLE) {
        if (transport->in_discard_state || !transport->has_reassembly) return;
        if (transport->reassembly.len + length > limit) {
            transport->has_reassembly = false;
            gb_buf_clear(&transport->reassembly);
            transport->in_discard_state = true;
            report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                         GB_TRANSPORT_RESULT_EXCEED_MAX_SIZE, "reassembly exceeds MAX_RX_BUF");
            return;
        }
        gb_buf_append(&transport->reassembly, payload, length);
    } else if (type == GB_RELIABLE_FRAME_END_OR_SINGLE) {
        if (transport->in_discard_state) {
            transport->in_discard_state = false;
            return;
        }
        if (transport->has_reassembly) {
            if (transport->reassembly.len + length > limit) {
                transport->has_reassembly = false;
                gb_buf_clear(&transport->reassembly);
                report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                             GB_TRANSPORT_RESULT_EXCEED_MAX_SIZE, "reassembly exceeds MAX_RX_BUF");
                return;
            }
            gb_buf_append(&transport->reassembly, payload, length);
            transport->has_reassembly = false;
            if (transport->on_message)
                transport->on_message(transport->user, transport->reassembly.data,
                                      transport->reassembly.len);
            gb_buf_clear(&transport->reassembly);
        } else {
            if (length > limit) {
                report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                             GB_TRANSPORT_RESULT_EXCEED_MAX_SIZE, "single frame exceeds MAX_RX_BUF");
                return;
            }
            if (transport->on_message) transport->on_message(transport->user, payload, length);
        }
    }
}

static void handle_reliable_data(gb_reliable_transport *transport, uint8_t type,
                                 uint8_t seq, const uint8_t *payload, size_t length,
                                 uint64_t now_ms)
{
    uint8_t diff = (uint8_t)(seq - transport->rx_next);
    if (diff == 0) {
        transport->rx_next = (uint8_t)(transport->rx_next + 1);
        transport->has_last_delivered_seq = true;
        transport->last_delivered_seq = seq;
        transport->in_order_since_ack++;
        deliver_reassemble(transport, type, payload, length, now_ms);
        uint8_t wnd_threshold = transport->peer_window ? transport->peer_window : 1;
        if (type == GB_RELIABLE_FRAME_END_OR_SINGLE ||
            transport->in_order_since_ack >= wnd_threshold) {
            send_cumulative_ack(transport);
        } else {
            transport->has_delayed_ack_deadline = true;
            transport->delayed_ack_deadline = now_ms + transport->config.delayed_ack_ms;
        }
    } else if (diff <= 127) {
        transport->has_delayed_ack_deadline = false;
        if (transport->has_last_delivered_seq)
            send_ack(transport, transport->last_delivered_seq);
    } else {
        transport->has_delayed_ack_deadline = false;
        if (transport->has_last_delivered_seq)
            send_ack(transport, transport->last_delivered_seq);
    }
}

static void retransmit_all_unacked(gb_reliable_transport *transport, uint64_t now_ms)
{
    reliable_record *records = (reliable_record *)transport->unacked;
    for (size_t i = 0; i < transport->unacked_count; i++)
        emit_reliable(transport, records[i].type, records[i].seq,
                      records[i].payload, records[i].length);
    if (!transport->has_retransmit_deadline && transport->unacked_count > 0) {
        transport->has_retransmit_deadline = true;
        transport->retransmit_deadline = now_ms + transport->current_rto_ms;
    }
}

static void handle_ack(gb_reliable_transport *transport, uint8_t ack_seq, uint64_t now_ms)
{
    if (!transport->is_synced || transport->unacked_count == 0) return;
    uint8_t diff = (uint8_t)(ack_seq - transport->last_ack_seq);
    if (diff >= 1 && diff <= 127) {
        reliable_record *records = (reliable_record *)transport->unacked;
        size_t index = transport->unacked_count;
        for (size_t i = 0; i < transport->unacked_count; i++) {
            if (records[i].seq == ack_seq) { index = i; break; }
        }
        if (index == transport->unacked_count) return;
        for (size_t i = 0; i <= index; i++) free(records[i].payload);
        size_t remaining = transport->unacked_count - (index + 1);
        if (remaining > 0) memmove(records, records + index + 1, remaining * sizeof(*records));
        transport->unacked_count = remaining;
        transport->last_ack_seq = ack_seq;
        transport->fast_retransmit_done = false;
        transport->retry_count = 0;
        transport->current_rto_ms = transport->config.initial_rto_ms;
        if (transport->unacked_count == 0) transport->has_retransmit_deadline = false;
        else {
            transport->has_retransmit_deadline = true;
            transport->retransmit_deadline = now_ms + transport->current_rto_ms;
        }
        drain_unsent(transport, now_ms);
    } else if (diff == 0) {
        if (!transport->fast_retransmit_done && transport->unacked_count > 0) {
            transport->fast_retransmit_done = true;
            retransmit_all_unacked(transport, now_ms);
        }
    }
}

void gb_reliable_receive(gb_reliable_transport *transport,
                         const gb_transport_frame *frame, uint64_t now_ms)
{
    if (frame->flag.is_reliable) {
        if (!transport->is_synced || !frame->has_seq) return;
        if (frame->flag.type == GB_RELIABLE_FRAME_ACK) {
            handle_ack(transport, frame->seq, now_ms);
        } else {
            handle_reliable_data(transport, frame->flag.type, frame->seq,
                                 frame->payload.data, frame->payload.len, now_ms);
        }
    } else {
        switch (frame->flag.type) {
        case GB_UNRELIABLE_FRAME_DATA:
            if (transport->on_message)
                transport->on_message(transport->user, frame->payload.data, frame->payload.len);
            break;
        case GB_UNRELIABLE_FRAME_SYNC_REQUEST:
            receive_sync_request(transport);
            break;
        case GB_UNRELIABLE_FRAME_SYNC_RESPONSE:
            receive_sync_response(transport, frame, now_ms);
            break;
        case GB_UNRELIABLE_FRAME_SYNC_CONFIRM:
            receive_sync_confirm(transport, frame, now_ms);
            break;
        default:
            break;
        }
    }
}

void gb_reliable_tick(gb_reliable_transport *transport, uint64_t now_ms)
{
    if (transport->has_delayed_ack_deadline && now_ms >= transport->delayed_ack_deadline) {
        transport->has_delayed_ack_deadline = false;
        if (transport->has_last_delivered_seq && transport->in_order_since_ack > 0)
            send_ack(transport, transport->last_delivered_seq);
    }

    if (transport->pending_sync && now_ms >= transport->pending_deadline) {
        if (transport->pending_retries >= transport->config.max_sync_retransmits) {
            transport->pending_sync = false;
            report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                         GB_TRANSPORT_RESULT_RETRY_EXCEEDED, "sync request retransmit limit");
        } else {
            transport->pending_retries++;
            transport->pending_deadline = now_ms + transport->config.sync_timeout_ms;
            emit_sync_request(transport);
        }
    }

    if (transport->has_retransmit_deadline && now_ms >= transport->retransmit_deadline &&
        transport->unacked_count > 0) {
        if (transport->retry_count >= transport->config.max_retransmits) {
            size_t count = transport->unacked_count + transport->unsent_count;
            size_t dummy_cap;
            records_clear(transport->unacked, &transport->unacked_count,
                          &transport->unacked_cap);
            transport->unacked = NULL;
            records_clear(transport->unsent, &transport->unsent_count,
                          &transport->unsent_cap);
            transport->unsent = NULL;
            (void)dummy_cap;
            transport->has_retransmit_deadline = false;
            transport->retry_count = 0;
            transport->current_rto_ms = transport->config.initial_rto_ms;
            char detail[64];
            snprintf(detail, sizeof(detail), "dropped %u frames", (unsigned)count);
            report_event(transport, GB_TRANSPORT_EVENT_RESULT,
                         GB_TRANSPORT_RESULT_RETRY_EXCEEDED, detail);
        } else {
            transport->retry_count++;
            uint32_t doubled = transport->current_rto_ms > transport->config.max_rto_ms / 2
                                   ? transport->config.max_rto_ms
                                   : transport->current_rto_ms * 2;
            if (doubled > transport->config.max_rto_ms) doubled = transport->config.max_rto_ms;
            transport->current_rto_ms = doubled;
            transport->has_retransmit_deadline = false;
            retransmit_all_unacked(transport, now_ms);
            transport->has_retransmit_deadline = true;
            transport->retransmit_deadline = now_ms + transport->current_rto_ms;
        }
    } else if (transport->has_retransmit_deadline && transport->unacked_count == 0) {
        transport->has_retransmit_deadline = false;
    }

    if (transport->has_reassembly &&
        now_ms - transport->reassembly_started_at >= transport->config.reassembly_timeout_ms) {
        transport->has_reassembly = false;
        gb_buf_clear(&transport->reassembly);
        transport->in_discard_state = true;
        report_event(transport, GB_TRANSPORT_EVENT_REASSEMBLY_TIMEOUT,
                     GB_TRANSPORT_RESULT_SUCCESS, NULL);
    }
}
