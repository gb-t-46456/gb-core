#ifndef GBCORE_GB_TRANSPORT_H
#define GBCORE_GB_TRANSPORT_H

#include "gbcore/stack/codec/gb_codec.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Application transport layer constants (GB/T 46456 Part 1 §7.1.2). */
#define GB_TRANSPORT_DEFAULT_MSS 1400u
#define GB_TRANSPORT_DEFAULT_WINDOW 4u
#define GB_TRANSPORT_DEFAULT_MAX_RX_BUF 8192u
#define GB_TRANSPORT_MAX_WINDOW 127u
#define GB_TRANSPORT_DEFAULT_RTO_MS 500u
#define GB_TRANSPORT_MAX_RTO_MS 8000u
#define GB_TRANSPORT_MAX_RETRANSMITS 5u
#define GB_TRANSPORT_DEFAULT_SYNC_TIMEOUT_MS 500u
#define GB_TRANSPORT_MAX_SYNC_RETRANSMITS 5u
#define GB_TRANSPORT_DELAYED_ACK_MS 10u
#define GB_TRANSPORT_REASSEMBLY_TIMEOUT_MS 40000u
#define GB_TRANSPORT_MAX_MESSAGE_SIZE 65535u
#define GB_TRANSPORT_OPTION_TRANS_PARAMS 0x01u
#define GB_TRANSPORT_TRANS_PARAMS_LEN 7u

/* Flag byte (table 7-1-2 / 7-1-3). */
typedef struct gb_transport_flag {
    uint8_t version;
    bool is_extended;
    bool is_reliable;
    uint8_t type; /* 2 bits */
    uint8_t reserve;
} gb_transport_flag;

#define GB_RELIABLE_FRAME_END_OR_SINGLE 0u
#define GB_RELIABLE_FRAME_START 1u
#define GB_RELIABLE_FRAME_MIDDLE 2u
#define GB_RELIABLE_FRAME_ACK 3u

#define GB_UNRELIABLE_FRAME_DATA 0u
#define GB_UNRELIABLE_FRAME_SYNC_REQUEST 1u
#define GB_UNRELIABLE_FRAME_SYNC_RESPONSE 2u
#define GB_UNRELIABLE_FRAME_SYNC_CONFIRM 3u

void gb_transport_flag_decode(uint8_t raw, gb_transport_flag *out);
uint8_t gb_transport_flag_encode(const gb_transport_flag *flag);

typedef struct gb_transport_params {
    uint8_t tx_window;
    uint16_t max_rx_buf;
    uint8_t sync_nonce[4];
} gb_transport_params;

typedef struct gb_transport_frame {
    gb_transport_flag flag;
    bool has_seq;
    uint8_t seq;
    bool has_params;
    gb_transport_params params;
    gb_buf payload;
} gb_transport_frame;

void gb_transport_frame_init(gb_transport_frame *frame);
void gb_transport_frame_free(gb_transport_frame *frame);
/* Encodes into `out` (appends). Returns false on invalid frame. */
bool gb_transport_frame_encode(const gb_transport_frame *frame, gb_buf *out);
/* Decodes exactly one frame from `data[0..len)`. Returns false on any error. */
bool gb_transport_frame_decode(const uint8_t *data, size_t len, gb_transport_frame *out);

/* Transport events reported to the upper layer. */
typedef enum gb_transport_event_type {
    GB_TRANSPORT_EVENT_SYNC_COMPLETED = 0,
    GB_TRANSPORT_EVENT_RESULT = 1,
    GB_TRANSPORT_EVENT_REASSEMBLY_TIMEOUT = 2
} gb_transport_event_type;

/* Local transport result codes (table 7-1-6). */
#define GB_TRANSPORT_RESULT_SUCCESS 0x00u
#define GB_TRANSPORT_RESULT_RETRY_EXCEEDED 0x01u
#define GB_TRANSPORT_RESULT_EXCEED_MAX_SIZE 0x02u
#define GB_TRANSPORT_RESULT_SYNC_DONE 0x03u

typedef struct gb_reliable_config {
    uint32_t mss;
    uint8_t tx_window;
    uint16_t max_rx_buf;
    uint32_t initial_rto_ms;
    uint32_t max_rto_ms;
    uint32_t max_retransmits;
    uint32_t sync_timeout_ms;
    uint32_t max_sync_retransmits;
    uint32_t delayed_ack_ms;
    uint32_t reassembly_timeout_ms;
} gb_reliable_config;

void gb_reliable_config_default(gb_reliable_config *config);

typedef void (*gb_transport_send_fn)(void *user, const uint8_t *data, size_t len);
typedef void (*gb_transport_message_fn)(void *user, const uint8_t *data, size_t len);
typedef void (*gb_transport_event_fn)(void *user, gb_transport_event_type event,
                                      uint8_t result_code, const char *detail);

/* Per-peer reliable transport state machine (Part 1 §7.1.2). */
typedef struct gb_reliable_transport {
    gb_reliable_config config;
    void *user;
    gb_transport_send_fn send_raw;
    gb_transport_message_fn on_message;
    gb_transport_event_fn on_event;

    bool pending_sync;
    uint8_t pending_nonce[4];
    uint32_t pending_retries;
    uint64_t pending_deadline;

    bool has_responder_nonce;
    uint8_t responder_nonce[4];

    bool is_synced;
    uint8_t peer_window;
    uint16_t peer_max_rx_buf;

    uint8_t tx_next;
    void *unacked;
    size_t unacked_count;
    size_t unacked_cap;
    void *unsent;
    size_t unsent_count;
    size_t unsent_cap;
    uint8_t last_ack_seq;
    bool fast_retransmit_done;
    uint32_t retry_count;
    uint32_t current_rto_ms;
    bool has_retransmit_deadline;
    uint64_t retransmit_deadline;

    uint8_t rx_next;
    bool has_last_delivered_seq;
    uint8_t last_delivered_seq;
    uint32_t in_order_since_ack;
    bool has_delayed_ack_deadline;
    uint64_t delayed_ack_deadline;
    gb_buf reassembly;
    bool has_reassembly;
    uint64_t reassembly_started_at;
    bool in_discard_state;
} gb_reliable_transport;

/* Initializes transport for a caller-owned struct. Returns false on OOM. */
bool gb_reliable_init(gb_reliable_transport *transport,
                      const gb_reliable_config *config, void *user,
                      gb_transport_send_fn send_raw,
                      gb_transport_message_fn on_message,
                      gb_transport_event_fn on_event);
void gb_reliable_free(gb_reliable_transport *transport);
void gb_reliable_reset(gb_reliable_transport *transport);

void gb_reliable_local_params(const gb_reliable_transport *transport,
                              gb_transport_params *out);
uint8_t gb_reliable_send_window(const gb_reliable_transport *transport);

/* All functions drive timers from the explicit `now_ms` timestamp. */
void gb_reliable_initiate_sync(gb_reliable_transport *transport, uint64_t now_ms);
/* Returns 0 on success, 1 if not synced, 2 if message exceeds limit. */
int gb_reliable_send(gb_reliable_transport *transport,
                     const uint8_t *message, size_t length, uint64_t now_ms);
/* Returns 0 on success, 2 if payload exceeds MSS. */
int gb_reliable_send_unreliable(gb_reliable_transport *transport,
                                const uint8_t *payload, size_t length);
void gb_reliable_receive(gb_reliable_transport *transport,
                         const gb_transport_frame *frame, uint64_t now_ms);
void gb_reliable_tick(gb_reliable_transport *transport, uint64_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_TRANSPORT_H */
