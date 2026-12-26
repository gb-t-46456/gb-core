#ifndef GBCORE_GB_SESSION_H
#define GBCORE_GB_SESSION_H

#include "gbcore/stack/codec/gb_codec.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GB_SESSION_FLAG_ENCRYPTED 0x01u
#define GB_SESSION_FLAG_HAS_SRC_DID 0x02u
#define GB_SESSION_FLAG_GROUP 0x04u
#define GB_SESSION_FLAG_HAS_DST_DID 0x08u
#define GB_SESSION_DID_LENGTH 11u
#define GB_SESSION_ID_LENGTH 2u
#define GB_SESSION_MSG_ID_LENGTH 4u
/* Session encryption MIC length (Part 1 §8.8.3.3): 8 bytes on IP bearers
 * (UDP), 4 bytes on non-IP bearers (BLE/SLE/SLB). Fixed within a session. */
#define GB_SESSION_MIC_LENGTH 8u
#define GB_SESSION_MIC_LENGTH_NON_IP 4u

/* Plaintext session frame (association / session establishment). */
typedef struct gb_session_plain_frame {
    uint8_t flag;
    bool has_src_did;
    uint8_t src_did[GB_SESSION_DID_LENGTH];
    bool has_dst_did;
    uint8_t dst_did[GB_SESSION_DID_LENGTH];
    gb_buf payload;
} gb_session_plain_frame;

void gb_session_plain_frame_init(gb_session_plain_frame *frame);
void gb_session_plain_frame_free(gb_session_plain_frame *frame);
bool gb_session_plain_flag_valid(uint8_t flag);
bool gb_session_encode_plain(uint8_t flag, const uint8_t *src_did,
                             const uint8_t *dst_did,
                             const uint8_t *payload, size_t payload_len,
                             gb_buf *out);
bool gb_session_decode_plain(const uint8_t *data, size_t len,
                             gb_session_plain_frame *out);

/* Outer envelope of an encrypted frame. Pointers alias the input buffer. */
typedef struct gb_session_envelope {
    uint8_t flag;
    uint16_t session_id;
    const uint8_t *message_header;
    size_t header_len;
    const uint8_t *cipher_and_mic;
    size_t cipher_len;
} gb_session_envelope;

bool gb_session_parse_encrypted_envelope(const uint8_t *data, size_t len,
                                         gb_session_envelope *out);

typedef struct gb_session_cipher {
    uint8_t session_key[16];
    uint16_t local_session_id;
    uint16_t peer_session_id;
    uint8_t local_direction; /* 0 initiator, 1 responder */
    uint8_t obfuscation_key[16];
    uint8_t mic_length; /* GB_SESSION_MIC_LENGTH or GB_SESSION_MIC_LENGTH_NON_IP */
} gb_session_cipher;

void gb_session_cipher_init(gb_session_cipher *cipher, const uint8_t session_key[16],
                            uint16_t local_session_id, uint16_t peer_session_id,
                            uint8_t local_direction);
/* Selects the MIC length for the bearer; accepts only 4 or 8 bytes. */
void gb_session_cipher_set_mic_length(gb_session_cipher *cipher, uint8_t mic_length);
void gb_session_nonce(uint8_t direction, uint8_t session_flag,
                      uint16_t session_id, uint32_t msg_id, uint8_t nonce[12]);

/* `flag` must not contain ENCRYPTED; it is added automatically. */
bool gb_session_seal(const gb_session_cipher *cipher,
                     const uint8_t *plaintext, size_t plaintext_len,
                     uint32_t msg_id, uint8_t flag,
                     const uint8_t *src_did, const uint8_t *dst_did,
                     gb_buf *out);

typedef enum gb_session_open_result {
    GB_SESSION_OPEN_OK = 0,
    GB_SESSION_OPEN_INVALID = 1,
    GB_SESSION_OPEN_UNKNOWN_SESSION = 2,
    GB_SESSION_OPEN_AUTH_FAILED = 3
} gb_session_open_result;

typedef struct gb_session_frame {
    uint8_t flag;
    uint16_t session_id;
    uint32_t msg_id;
    bool has_src_did;
    uint8_t src_did[GB_SESSION_DID_LENGTH];
    bool has_dst_did;
    uint8_t dst_did[GB_SESSION_DID_LENGTH];
    gb_buf payload;
} gb_session_frame;

void gb_session_frame_init(gb_session_frame *frame);
void gb_session_frame_free(gb_session_frame *frame);

/* Performs deobfuscation, MIC verification and MsgID != 0 checks.
 * The caller enforces MsgID monotonicity after a successful open. */
gb_session_open_result gb_session_open(const gb_session_cipher *cipher,
                                       const uint8_t *wire, size_t wire_len,
                                       gb_session_frame *out);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_SESSION_H */
