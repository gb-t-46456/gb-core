#include "test_util.h"

#include "gbcore/stack/transport/gb_session.h"
#include "gbcore/stack/transport/gb_transport.h"

#include <stdlib.h>

typedef struct endpoint {
    gb_reliable_transport transport;

    uint8_t *out[512];
    size_t out_len[512];
    size_t out_count;

    uint8_t *messages[64];
    size_t message_len[64];
    size_t message_count;

    int sync_events;
    int result_events;
    uint8_t last_result;
    int reassembly_timeouts;
} endpoint;

typedef struct pair {
    endpoint a;
    endpoint b;
} pair;

static void push_frame(endpoint *ep, const uint8_t *data, size_t len)
{
    if (ep->out_count >= sizeof(ep->out) / sizeof(ep->out[0])) return;
    uint8_t *copy = (uint8_t *)malloc(len ? len : 1);
    if (!copy) return;
    if (len) memcpy(copy, data, len);
    ep->out[ep->out_count] = copy;
    ep->out_len[ep->out_count] = len;
    ep->out_count++;
}

static void ep_send(void *user, const uint8_t *data, size_t len)
{
    push_frame((endpoint *)user, data, len);
}

static void ep_message(void *user, const uint8_t *data, size_t len)
{
    endpoint *ep = (endpoint *)user;
    if (ep->message_count >= sizeof(ep->messages) / sizeof(ep->messages[0])) return;
    uint8_t *copy = (uint8_t *)malloc(len ? len : 1);
    if (!copy) return;
    if (len) memcpy(copy, data, len);
    ep->messages[ep->message_count] = copy;
    ep->message_len[ep->message_count] = len;
    ep->message_count++;
}

static void ep_event(void *user, gb_transport_event_type event,
                     uint8_t result_code, const char *detail)
{
    (void)detail;
    endpoint *ep = (endpoint *)user;
    if (event == GB_TRANSPORT_EVENT_SYNC_COMPLETED) ep->sync_events++;
    else if (event == GB_TRANSPORT_EVENT_RESULT) {
        ep->result_events++;
        ep->last_result = result_code;
    } else if (event == GB_TRANSPORT_EVENT_REASSEMBLY_TIMEOUT) {
        ep->reassembly_timeouts++;
    }
}

static void ep_clear_messages(endpoint *ep)
{
    for (size_t i = 0; i < ep->message_count; i++) free(ep->messages[i]);
    ep->message_count = 0;
}

static void ep_drop_out(endpoint *ep)
{
    for (size_t i = 0; i < ep->out_count; i++) free(ep->out[i]);
    ep->out_count = 0;
}

static void ep_free(endpoint *ep)
{
    ep_drop_out(ep);
    ep_clear_messages(ep);
    gb_reliable_free(&ep->transport);
}

static void pair_init(pair *p, const gb_reliable_config *cfg_a,
                      const gb_reliable_config *cfg_b)
{
    memset(p, 0, sizeof(*p));
    gb_reliable_config def;
    gb_reliable_config_default(&def);
    if (!cfg_a) cfg_a = &def;
    if (!cfg_b) cfg_b = &def;
    gb_reliable_init(&p->a.transport, cfg_a, &p->a, ep_send, ep_message, ep_event);
    gb_reliable_init(&p->b.transport, cfg_b, &p->b, ep_send, ep_message, ep_event);
}

static void pair_free(pair *p)
{
    ep_free(&p->a);
    ep_free(&p->b);
}

static bool pair_pump(pair *p, uint64_t now)
{
    for (int rounds = 0; rounds < 10000; rounds++) {
        endpoint *sender = NULL;
        endpoint *receiver = NULL;
        if (p->a.out_count > 0) {
            sender = &p->a;
            receiver = &p->b;
        } else if (p->b.out_count > 0) {
            sender = &p->b;
            receiver = &p->a;
        }
        if (!sender) return true;
        uint8_t *wire = sender->out[0];
        size_t wire_len = sender->out_len[0];
        if (sender->out_count > 1) {
            memmove(sender->out, sender->out + 1,
                    (sender->out_count - 1) * sizeof(sender->out[0]));
            memmove(sender->out_len, sender->out_len + 1,
                    (sender->out_count - 1) * sizeof(sender->out_len[0]));
        }
        sender->out_count--;
        gb_transport_frame frame;
        bool ok = gb_transport_frame_decode(wire, wire_len, &frame);
        free(wire);
        if (!ok) continue;
        gb_reliable_receive(&receiver->transport, &frame, now);
        gb_transport_frame_free(&frame);
    }
    return false;
}

static gb_reliable_config small_config(void)
{
    gb_reliable_config cfg;
    gb_reliable_config_default(&cfg);
    cfg.mss = 64;
    cfg.tx_window = 4;
    cfg.max_rx_buf = 256;
    cfg.initial_rto_ms = 50;
    cfg.max_rto_ms = 200;
    cfg.max_retransmits = 3;
    cfg.sync_timeout_ms = 100;
    cfg.max_sync_retransmits = 3;
    cfg.delayed_ack_ms = 10;
    cfg.reassembly_timeout_ms = 200;
    return cfg;
}

static void pair_sync(pair *p, uint64_t now)
{
    gb_reliable_initiate_sync(&p->a.transport, now);
    CHECK(pair_pump(p, now));
    CHECK(p->a.transport.is_synced);
    CHECK(p->b.transport.is_synced);
    CHECK_INT_EQ(p->a.sync_events, 1);
    CHECK_INT_EQ(p->b.sync_events, 1);
}

static void test_frames(void)
{
    gb_transport_flag flag;
    memset(&flag, 0, sizeof(flag));
    flag.version = 0;
    flag.is_extended = true;
    flag.is_reliable = true;
    flag.type = GB_RELIABLE_FRAME_START;
    flag.reserve = 0;
    uint8_t raw = gb_transport_flag_encode(&flag);
    CHECK_INT_EQ(raw, 0x08u | 0x10u | (1u << 5));
    gb_transport_flag decoded_flag;
    gb_transport_flag_decode(raw, &decoded_flag);
    CHECK_INT_EQ(decoded_flag.version, 0);
    CHECK(decoded_flag.is_extended);
    CHECK(decoded_flag.is_reliable);
    CHECK_INT_EQ(decoded_flag.type, GB_RELIABLE_FRAME_START);
    CHECK_INT_EQ(decoded_flag.reserve, 0);

    gb_transport_frame frame;
    gb_transport_frame_init(&frame);
    frame.flag = flag;
    frame.has_seq = true;
    frame.seq = 7;
    frame.has_params = true;
    frame.params.tx_window = 4;
    frame.params.max_rx_buf = 1400;
    const uint8_t nonce[4] = { 1, 2, 3, 4 };
    memcpy(frame.params.sync_nonce, nonce, 4);
    const uint8_t payload[] = { 0xAA, 0xBB, 0xCC };
    CHECK(gb_buf_append(&frame.payload, payload, sizeof(payload)));
    gb_buf wire;
    gb_buf_init(&wire);
    CHECK(gb_transport_frame_encode(&frame, &wire));
    CHECK_INT_EQ(wire.data[0], raw);
    CHECK_INT_EQ(wire.data[1], 7);
    CHECK_INT_EQ(wire.data[2], (uint16_t)(2 + 9 + 3) & 0xFF);
    CHECK_INT_EQ(wire.data[3], (uint16_t)(2 + 9 + 3) >> 8);

    gb_transport_frame out;
    CHECK(gb_transport_frame_decode(wire.data, wire.len, &out));
    CHECK(out.flag.is_reliable && out.flag.is_extended);
    CHECK(out.has_seq && out.seq == 7);
    CHECK(out.has_params);
    CHECK_INT_EQ(out.params.tx_window, 4);
    CHECK_INT_EQ(out.params.max_rx_buf, 1400);
    CHECK_BYTES_EQ(out.params.sync_nonce, nonce, 4);
    CHECK_INT_EQ(out.payload.len, 3);
    CHECK_BYTES_EQ(out.payload.data, payload, 3);
    gb_transport_frame_free(&out);
    CHECK(!gb_transport_frame_decode(wire.data, wire.len - 1, &out));
    gb_transport_frame_free(&frame);

    /* Invalid frames rejected by encoder. */
    gb_transport_frame_init(&frame);
    frame.flag.version = 1;
    CHECK(!gb_transport_frame_encode(&frame, &wire));
    frame.flag.version = 0;
    frame.flag.is_reliable = true;
    frame.has_seq = false;
    CHECK(!gb_transport_frame_encode(&frame, &wire));
    gb_buf_free(&wire);
    gb_transport_frame_free(&frame);
}

static void test_reliable_core(void)
{
    gb_reliable_config cfg = small_config();
    pair p;
    pair_init(&p, &cfg, &cfg);

    const uint8_t sample[] = { 1, 2, 3 };
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, sample, sizeof(sample), 1000), 1);
    CHECK_INT_EQ(gb_reliable_send_unreliable(&p.a.transport, sample, sizeof(sample)), 0);
    CHECK(pair_pump(&p, 1000));
    CHECK_INT_EQ(p.b.message_count, 1);
    CHECK_INT_EQ(p.b.message_len[0], 3);
    CHECK_BYTES_EQ(p.b.messages[0], sample, 3);
    ep_clear_messages(&p.b);
    uint8_t big_unreliable[65];
    memset(big_unreliable, 0x22, sizeof(big_unreliable));
    CHECK_INT_EQ(gb_reliable_send_unreliable(&p.a.transport, big_unreliable,
                                             sizeof(big_unreliable)), 2);

    pair_sync(&p, 1000);
    CHECK_INT_EQ(gb_reliable_send_window(&p.a.transport), 4);
    gb_transport_params params;
    gb_reliable_local_params(&p.a.transport, &params);
    CHECK_INT_EQ(params.tx_window, cfg.tx_window);
    CHECK_INT_EQ(params.max_rx_buf, cfg.max_rx_buf);

    uint8_t msg150[150];
    for (size_t i = 0; i < sizeof(msg150); i++) msg150[i] = (uint8_t)(i * 3);
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, msg150, sizeof(msg150), 1000), 0);
    CHECK(pair_pump(&p, 1000));
    CHECK_INT_EQ(p.b.message_count, 1);
    CHECK_INT_EQ(p.b.message_len[0], 150);
    CHECK_BYTES_EQ(p.b.messages[0], msg150, 150);
    CHECK_INT_EQ(p.a.transport.unacked_count, 0);
    CHECK_INT_EQ(p.a.transport.unsent_count, 0);
    ep_clear_messages(&p.b);

    /* Two fragmented messages sent back-to-back exercise window flow control. */
    uint8_t msg_a[150], msg_b[150];
    for (size_t i = 0; i < 150; i++) {
        msg_a[i] = (uint8_t)i;
        msg_b[i] = (uint8_t)(255 - i);
    }
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, msg_a, sizeof(msg_a), 1000), 0);
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, msg_b, sizeof(msg_b), 1000), 0);
    CHECK(pair_pump(&p, 1000));
    CHECK_INT_EQ(p.b.message_count, 2);
    CHECK_INT_EQ(p.b.message_len[0], 150);
    CHECK_INT_EQ(p.b.message_len[1], 150);
    CHECK_BYTES_EQ(p.b.messages[0], msg_a, 150);
    CHECK_BYTES_EQ(p.b.messages[1], msg_b, 150);
    CHECK_INT_EQ(p.a.transport.unacked_count, 0);
    ep_clear_messages(&p.b);

    /* Maximum message size and oversize rejection. */
    uint8_t max_msg[256];
    for (size_t i = 0; i < sizeof(max_msg); i++) max_msg[i] = (uint8_t)(i ^ 0x5A);
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, max_msg, sizeof(max_msg), 1000), 0);
    CHECK(pair_pump(&p, 1000));
    CHECK_INT_EQ(p.b.message_count, 1);
    CHECK_INT_EQ(p.b.message_len[0], 256);
    CHECK_BYTES_EQ(p.b.messages[0], max_msg, 256);
    ep_clear_messages(&p.b);

    uint8_t too_big[257];
    memset(too_big, 0x33, sizeof(too_big));
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, too_big, sizeof(too_big), 1000), 2);

    /* Reverse direction also works with the same window. */
    const uint8_t reply[] = "pong";
    CHECK_INT_EQ(gb_reliable_send(&p.b.transport, reply, 4, 1000), 0);
    pair_pump(&p, 1000);
    CHECK_INT_EQ(p.a.message_count, 1);
    CHECK_INT_EQ(p.a.message_len[0], 4);
    CHECK_BYTES_EQ(p.a.messages[0], reply, 4);

    pair_free(&p);
}

static void test_reliable_retransmit(void)
{
    gb_reliable_config cfg = small_config();
    pair p;
    pair_init(&p, &cfg, &cfg);
    pair_sync(&p, 1000);

    const uint8_t msg[] = "retransmit-me";
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, msg, sizeof(msg) - 1, 1000), 0);
    CHECK(p.a.out_count > 0);
    ep_drop_out(&p.a);
    CHECK_INT_EQ(p.b.message_count, 0);

    uint64_t now = 1000 + cfg.initial_rto_ms;
    gb_reliable_tick(&p.a.transport, now);
    CHECK_INT_EQ(p.a.transport.retry_count, 1);
    CHECK(p.a.out_count > 0);
    CHECK(pair_pump(&p, now));
    CHECK_INT_EQ(p.b.message_count, 1);
    CHECK_INT_EQ(p.b.message_len[0], sizeof(msg) - 1);
    CHECK_BYTES_EQ(p.b.messages[0], msg, sizeof(msg) - 1);
    CHECK_INT_EQ(p.a.transport.unacked_count, 0);
    CHECK_INT_EQ(p.a.transport.retry_count, 0);
    pair_free(&p);

    /* Drop every retransmission until the retry limit is exceeded. */
    pair_init(&p, &cfg, &cfg);
    pair_sync(&p, 1000);
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, msg, sizeof(msg) - 1, 1000), 0);
    ep_drop_out(&p.a);
    now = 1000;
    for (int i = 0; i < 10 && p.a.result_events == 0; i++) {
        now += 1000;
        gb_reliable_tick(&p.a.transport, now);
        ep_drop_out(&p.a);
    }
    CHECK_INT_EQ(p.a.result_events, 1);
    CHECK_INT_EQ(p.a.last_result, GB_TRANSPORT_RESULT_RETRY_EXCEEDED);
    CHECK_INT_EQ(p.a.transport.unacked_count, 0);
    CHECK_INT_EQ(p.a.transport.unsent_count, 0);
    CHECK_INT_EQ(p.b.message_count, 0);
    pair_free(&p);

    /* Sync retransmit timeout also reports retry exceeded. */
    pair_init(&p, &cfg, &cfg);
    gb_reliable_initiate_sync(&p.a.transport, 0);
    ep_drop_out(&p.a);
    now = 0;
    for (int i = 0; i < 10 && p.a.result_events == 0; i++) {
        now += 1000;
        gb_reliable_tick(&p.a.transport, now);
        ep_drop_out(&p.a);
    }
    CHECK_INT_EQ(p.a.result_events, 1);
    CHECK_INT_EQ(p.a.last_result, GB_TRANSPORT_RESULT_RETRY_EXCEEDED);
    CHECK(!p.a.transport.pending_sync);
    CHECK(!p.a.transport.is_synced);
    pair_free(&p);
}

static void test_reassembly_timeout(void)
{
    gb_reliable_config cfg = small_config();
    pair p;
    pair_init(&p, &cfg, &cfg);
    pair_sync(&p, 1000);

    uint8_t msg[150];
    memset(msg, 0x44, sizeof(msg));
    CHECK_INT_EQ(gb_reliable_send(&p.a.transport, msg, sizeof(msg), 1000), 0);
    CHECK(p.a.out_count >= 1);
    /* Deliver only the first (START) fragment to the receiver. */
    uint8_t *wire = p.a.out[0];
    size_t wire_len = p.a.out_len[0];
    if (p.a.out_count > 1) {
        memmove(p.a.out, p.a.out + 1, (p.a.out_count - 1) * sizeof(p.a.out[0]));
        memmove(p.a.out_len, p.a.out_len + 1,
                (p.a.out_count - 1) * sizeof(p.a.out_len[0]));
    }
    p.a.out_count--;
    gb_transport_frame frame;
    CHECK(gb_transport_frame_decode(wire, wire_len, &frame));
    free(wire);
    gb_reliable_receive(&p.b.transport, &frame, 1000);
    gb_transport_frame_free(&frame);
    ep_drop_out(&p.a);
    CHECK(p.b.transport.has_reassembly);
    CHECK_INT_EQ(p.b.message_count, 0);

    gb_reliable_tick(&p.b.transport, 1000 + cfg.reassembly_timeout_ms + 1);
    CHECK_INT_EQ(p.b.reassembly_timeouts, 1);
    CHECK(!p.b.transport.has_reassembly);
    CHECK_INT_EQ(p.b.message_count, 0);
    pair_free(&p);
}

static void test_plain_session_frames(void)
{
    const uint8_t src[11] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    const uint8_t dst[11] = { 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
    const uint8_t payload[] = { 0x11, 0x00, 0x22 };
    gb_buf wire;
    gb_buf_init(&wire);
    CHECK(gb_session_encode_plain(GB_SESSION_FLAG_HAS_SRC_DID | GB_SESSION_FLAG_HAS_DST_DID,
                                  src, dst, payload, sizeof(payload), &wire));
    CHECK_INT_EQ(wire.len, 1 + 11 + 11 + 3);
    CHECK_INT_EQ(wire.data[0], 0x0A);

    gb_session_plain_frame frame;
    gb_session_plain_frame_init(&frame);
    CHECK(gb_session_decode_plain(wire.data, wire.len, &frame));
    CHECK(frame.has_src_did && frame.has_dst_did);
    CHECK_BYTES_EQ(frame.src_did, src, 11);
    CHECK_BYTES_EQ(frame.dst_did, dst, 11);
    CHECK_INT_EQ(frame.payload.len, 3);
    CHECK_BYTES_EQ(frame.payload.data, payload, 3);
    gb_session_plain_frame_free(&frame);

    /* Missing DID bytes / encrypted flag rejected. */
    CHECK(!gb_session_decode_plain(wire.data, 5, &frame));
    CHECK(!gb_session_encode_plain(GB_SESSION_FLAG_ENCRYPTED, NULL, NULL,
                                   payload, sizeof(payload), &wire));
    CHECK(!gb_session_encode_plain(GB_SESSION_FLAG_HAS_SRC_DID, NULL, NULL,
                                   payload, sizeof(payload), &wire));
    CHECK(!gb_session_encode_plain(0x10, NULL, NULL, payload, sizeof(payload), &wire));
    CHECK(gb_session_plain_flag_valid(0x00));
    CHECK(gb_session_plain_flag_valid(0x08));
    CHECK(!gb_session_plain_flag_valid(0x04)); /* group without dst DID */
    CHECK(gb_session_plain_flag_valid(0x0C));
    gb_buf_free(&wire);
}

static void test_encrypted_session(void)
{
    uint8_t key[16];
    for (uint8_t i = 0; i < 16; i++) key[i] = (uint8_t)(0x80 + i);
    const uint16_t c_id = 0x1234;
    const uint16_t d_id = 0xABCD;
    gb_session_cipher client, server;
    gb_session_cipher_init(&client, key, c_id, d_id, 0);
    gb_session_cipher_init(&server, key, d_id, c_id, 1);

    const uint8_t src[11] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    const uint8_t dst[11] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 };
    const uint8_t plain[] = { 0x58, 0x01, 0x00 };
    gb_buf wire;
    gb_buf_init(&wire);
    CHECK(gb_session_seal(&client, plain, sizeof(plain), 1,
                          GB_SESSION_FLAG_HAS_SRC_DID | GB_SESSION_FLAG_HAS_DST_DID,
                          src, dst, &wire));
    CHECK_INT_EQ(wire.data[0], 0x0B);
    CHECK_INT_EQ(wire.data[1], (uint8_t)(d_id & 0xFF));
    CHECK_INT_EQ(wire.data[2], (uint8_t)(d_id >> 8));
    CHECK_INT_EQ(wire.len, 1 + 2 + 4 + 11 + 11 + 3 + 8);

    gb_session_envelope env;
    CHECK(gb_session_parse_encrypted_envelope(wire.data, wire.len, &env));
    CHECK_INT_EQ(env.flag, 0x0B);
    CHECK_INT_EQ(env.session_id, d_id);
    CHECK_INT_EQ(env.header_len, 4 + 22);
    CHECK_INT_EQ(env.cipher_len, 3 + 8);

    gb_session_frame frame;
    gb_session_frame_init(&frame);
    CHECK_INT_EQ(gb_session_open(&server, wire.data, wire.len, &frame), GB_SESSION_OPEN_OK);
    CHECK_INT_EQ(frame.session_id, d_id);
    CHECK_INT_EQ(frame.msg_id, 1);
    CHECK(frame.has_src_did && frame.has_dst_did);
    CHECK_BYTES_EQ(frame.src_did, src, 11);
    CHECK_BYTES_EQ(frame.dst_did, dst, 11);
    CHECK_INT_EQ(frame.payload.len, sizeof(plain));
    CHECK_BYTES_EQ(frame.payload.data, plain, sizeof(plain));
    gb_session_frame_free(&frame);

    /* Wrong session ID, wrong direction and tampering all fail cleanly. */
    gb_session_cipher wrong_id, wrong_dir;
    gb_session_cipher_init(&wrong_id, key, 0x9999, d_id, 1);
    CHECK_INT_EQ(gb_session_open(&wrong_id, wire.data, wire.len, &frame),
                 GB_SESSION_OPEN_UNKNOWN_SESSION);
    gb_session_cipher_init(&wrong_dir, key, d_id, c_id, 0);
    CHECK_INT_EQ(gb_session_open(&wrong_dir, wire.data, wire.len, &frame),
                 GB_SESSION_OPEN_AUTH_FAILED);
    uint8_t tampered[128];
    CHECK(wire.len <= sizeof(tampered));
    memcpy(tampered, wire.data, wire.len);
    tampered[wire.len - 1] ^= 0x01;
    CHECK_INT_EQ(gb_session_open(&server, tampered, wire.len, &frame),
                 GB_SESSION_OPEN_AUTH_FAILED);
    CHECK_INT_EQ(gb_session_open(&server, wire.data, 2, &frame),
                 GB_SESSION_OPEN_INVALID);
    CHECK(!gb_session_seal(&client, plain, sizeof(plain), 0, 0, NULL, NULL, &wire));
    gb_buf_free(&wire);

    /* Server replies on the same session (direction 1). */
    const uint8_t rsp[] = { 0x59, 0x01 };
    gb_buf_init(&wire);
    CHECK(gb_session_seal(&server, rsp, sizeof(rsp), 1, 0, NULL, NULL, &wire));
    gb_session_frame_init(&frame);
    CHECK_INT_EQ(gb_session_open(&client, wire.data, wire.len, &frame), GB_SESSION_OPEN_OK);
    CHECK_INT_EQ(frame.msg_id, 1);
    CHECK_INT_EQ(frame.payload.len, 2);
    CHECK_BYTES_EQ(frame.payload.data, rsp, 2);
    gb_session_frame_free(&frame);
    gb_buf_free(&wire);

    uint8_t nonce[12];
    gb_session_nonce(1, 0x01, 0x1234, 0x01020304, nonce);
    const uint8_t expected_nonce[12] = {
        1, 0x01, 0x34, 0x12, 0x04, 0x03, 0x02, 0x01, 0, 0, 0, 0
    };
    CHECK_BYTES_EQ(nonce, expected_nonce, 12);

    /* Known-answer vector generated by iish-core-swift GBSessionCipher:
     * 12-byte session nonce, 22-byte DID AAD and header obfuscation. */
    const uint8_t vector_key[16] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
    };
    const uint8_t vector_src[11] = {
        0xFE, 0xD7, 0xE4, 0x1B, 0xF5, 0xC7, 0x9E, 0x32, 0xD3, 0x19, 0x9C
    };
    const uint8_t vector_dst[11] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA
    };
    const uint8_t vector_plain[1] = { 0x0D };
    const uint8_t expected_wire[38] = {
        0x0B, 0x78, 0x56, 0xCD, 0xFD, 0x5A, 0xB5, 0x6B, 0xA5, 0xF1, 0xE6,
        0xAB, 0x0B, 0xA6, 0x6F, 0xB3, 0x55, 0xB0, 0xC4, 0x4B, 0xDE, 0x6D,
        0x27, 0x59, 0xD2, 0x53, 0xB0, 0x85, 0x40, 0x92, 0x5F, 0xF5, 0x4C,
        0x4D, 0x05, 0x2E, 0xA6, 0x43
    };
    gb_session_cipher vector_client, vector_server;
    gb_session_cipher_init(&vector_client, vector_key, 0x1234, 0x5678, 0);
    gb_session_cipher_init(&vector_server, vector_key, 0x5678, 0x1234, 1);
    gb_buf_init(&wire);
    CHECK(gb_session_seal(&vector_client, vector_plain, sizeof(vector_plain), 1,
                          GB_SESSION_FLAG_HAS_SRC_DID | GB_SESSION_FLAG_HAS_DST_DID,
                          vector_src, vector_dst, &wire));
    CHECK_BYTES_EQ(wire.data, expected_wire, sizeof(expected_wire));
    gb_buf_free(&wire);
    gb_session_frame_init(&frame);
    CHECK_INT_EQ(gb_session_open(&vector_server, expected_wire,
                                 sizeof(expected_wire), &frame),
                 GB_SESSION_OPEN_OK);
    CHECK_INT_EQ(frame.msg_id, 1);
    CHECK_INT_EQ(frame.payload.len, 1);
    CHECK_BYTES_EQ(frame.payload.data, vector_plain, 1);
    gb_session_frame_free(&frame);
}

int main(void)
{
    TEST_RUN(test_frames);
    TEST_RUN(test_reliable_core);
    TEST_RUN(test_reliable_retransmit);
    TEST_RUN(test_reassembly_timeout);
    TEST_RUN(test_plain_session_frames);
    TEST_RUN(test_encrypted_session);
    return test_summary("test_transport");
}
