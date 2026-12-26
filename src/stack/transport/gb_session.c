#include "gbcore/stack/transport/gb_session.h"
#include "gbcore/stack/crypto/gb_crypto.h"

#include <stdlib.h>
#include <string.h>

void gb_session_plain_frame_init(gb_session_plain_frame *frame)
{
    memset(frame, 0, sizeof(*frame));
    gb_buf_init(&frame->payload);
}

void gb_session_plain_frame_free(gb_session_plain_frame *frame)
{
    gb_buf_free(&frame->payload);
    memset(frame, 0, sizeof(*frame));
}

void gb_session_frame_init(gb_session_frame *frame)
{
    memset(frame, 0, sizeof(*frame));
    gb_buf_init(&frame->payload);
}

void gb_session_frame_free(gb_session_frame *frame)
{
    gb_buf_free(&frame->payload);
    memset(frame, 0, sizeof(*frame));
}

bool gb_session_plain_flag_valid(uint8_t flag)
{
    if ((flag & 0xF0u) != 0) return false;
    if ((flag & GB_SESSION_FLAG_GROUP) && !(flag & GB_SESSION_FLAG_HAS_DST_DID)) return false;
    return true;
}

bool gb_session_encode_plain(uint8_t flag, const uint8_t *src_did,
                             const uint8_t *dst_did,
                             const uint8_t *payload, size_t payload_len,
                             gb_buf *out)
{
    if (flag & GB_SESSION_FLAG_ENCRYPTED) return false;
    if (!gb_session_plain_flag_valid(flag)) return false;
    if ((flag & GB_SESSION_FLAG_HAS_SRC_DID) && !src_did) return false;
    if ((flag & GB_SESSION_FLAG_HAS_DST_DID) && !dst_did) return false;
    if (!gb_buf_append_byte(out, flag)) return false;
    if (src_did && (flag & GB_SESSION_FLAG_HAS_SRC_DID) &&
        !gb_buf_append(out, src_did, GB_SESSION_DID_LENGTH)) return false;
    if (dst_did && (flag & GB_SESSION_FLAG_HAS_DST_DID) &&
        !gb_buf_append(out, dst_did, GB_SESSION_DID_LENGTH)) return false;
    return gb_buf_append(out, payload, payload_len);
}

bool gb_session_decode_plain(const uint8_t *data, size_t len,
                             gb_session_plain_frame *out)
{
    if (!data || len < 1) return false;
    gb_session_plain_frame_init(out);
    uint8_t flag = data[0];
    if (!gb_session_plain_flag_valid(flag) || (flag & GB_SESSION_FLAG_ENCRYPTED))
        goto fail;
    out->flag = flag;
    size_t offset = 1;
    if (flag & GB_SESSION_FLAG_HAS_SRC_DID) {
        if (len - offset < GB_SESSION_DID_LENGTH) goto fail;
        out->has_src_did = true;
        memcpy(out->src_did, data + offset, GB_SESSION_DID_LENGTH);
        offset += GB_SESSION_DID_LENGTH;
    }
    if (flag & GB_SESSION_FLAG_HAS_DST_DID) {
        if (len - offset < GB_SESSION_DID_LENGTH) goto fail;
        out->has_dst_did = true;
        memcpy(out->dst_did, data + offset, GB_SESSION_DID_LENGTH);
        offset += GB_SESSION_DID_LENGTH;
    }
    if (!gb_buf_append(&out->payload, data + offset, len - offset)) goto fail;
    return true;
fail:
    gb_session_plain_frame_free(out);
    return false;
}

bool gb_session_parse_encrypted_envelope(const uint8_t *data, size_t len,
                                         gb_session_envelope *out)
{
    if (!data || len < 1) return false;
    uint8_t flag = data[0];
    if (!gb_session_plain_flag_valid(flag) || !(flag & GB_SESSION_FLAG_ENCRYPTED))
        return false;
    size_t header_len = 4 + ((flag & GB_SESSION_FLAG_HAS_SRC_DID) ? GB_SESSION_DID_LENGTH : 0) +
                        ((flag & GB_SESSION_FLAG_HAS_DST_DID) ? GB_SESSION_DID_LENGTH : 0);
    if (len < 1 + GB_SESSION_ID_LENGTH + header_len) return false;
    out->flag = flag;
    out->session_id = (uint16_t)(data[1] | ((uint16_t)data[2] << 8));
    out->message_header = data + 3;
    out->header_len = header_len;
    out->cipher_and_mic = data + 3 + header_len;
    out->cipher_len = len - 3 - header_len;
    return true;
}

void gb_session_cipher_init(gb_session_cipher *cipher, const uint8_t session_key[16],
                            uint16_t local_session_id, uint16_t peer_session_id,
                            uint8_t local_direction)
{
    memcpy(cipher->session_key, session_key, 16);
    cipher->local_session_id = local_session_id;
    cipher->peer_session_id = peer_session_id;
    cipher->local_direction = local_direction;
    static const uint8_t info[] = "obfuscation";
    gb_hkdf_sha256(session_key, 16, NULL, 0, info, sizeof(info) - 1,
                   cipher->obfuscation_key, 16);
    cipher->mic_length = GB_SESSION_MIC_LENGTH;
}

void gb_session_cipher_set_mic_length(gb_session_cipher *cipher, uint8_t mic_length)
{
    if (!cipher) return;
    if (mic_length != GB_SESSION_MIC_LENGTH &&
        mic_length != GB_SESSION_MIC_LENGTH_NON_IP)
        return;
    cipher->mic_length = mic_length;
}

static uint8_t session_mic_length(const gb_session_cipher *cipher)
{
    if (!cipher) return GB_SESSION_MIC_LENGTH;
    if (cipher->mic_length == GB_SESSION_MIC_LENGTH_NON_IP)
        return GB_SESSION_MIC_LENGTH_NON_IP;
    return GB_SESSION_MIC_LENGTH;
}

void gb_session_nonce(uint8_t direction, uint8_t session_flag,
                      uint16_t session_id, uint32_t msg_id, uint8_t nonce[12])
{
    nonce[0] = direction;
    nonce[1] = session_flag;
    nonce[2] = (uint8_t)(session_id & 0xFFu);
    nonce[3] = (uint8_t)(session_id >> 8);
    nonce[4] = (uint8_t)(msg_id & 0xFFu);
    nonce[5] = (uint8_t)((msg_id >> 8) & 0xFFu);
    nonce[6] = (uint8_t)((msg_id >> 16) & 0xFFu);
    nonce[7] = (uint8_t)((msg_id >> 24) & 0xFFu);
    memset(nonce + 8, 0, 4);
}

static void header_mask(const uint8_t key[16], const uint8_t *pseudonym,
                        size_t pseudonym_len, uint8_t *output, size_t length)
{
    uint8_t iv[15];
    memset(iv, 0, sizeof(iv));
    if (pseudonym_len > 15) pseudonym_len = 15;
    if (pseudonym_len > 0) memcpy(iv, pseudonym, pseudonym_len);
    size_t produced = 0;
    uint8_t block_index = 0;
    while (produced < length) {
        uint8_t block[16];
        uint8_t encrypted[16];
        block[0] = block_index++;
        memcpy(block + 1, iv, 15);
        gb_aes128_ecb_encrypt_block(key, block, encrypted);
        size_t take = length - produced;
        if (take > 16) take = 16;
        memcpy(output + produced, encrypted, take);
        produced += take;
    }
}

static void xor_header(const uint8_t key[16], const uint8_t *header, size_t length,
                       const uint8_t *pseudonym, size_t pseudonym_len, uint8_t *out)
{
    uint8_t mask[4 + 2 * GB_SESSION_DID_LENGTH];
    if (length > sizeof(mask)) return;
    header_mask(key, pseudonym, pseudonym_len, mask, length);
    for (size_t i = 0; i < length; i++) out[i] = (uint8_t)(header[i] ^ mask[i]);
}

bool gb_session_seal(const gb_session_cipher *cipher,
                     const uint8_t *plaintext, size_t plaintext_len,
                     uint32_t msg_id, uint8_t flag,
                     const uint8_t *src_did, const uint8_t *dst_did,
                     gb_buf *out)
{
    if (msg_id == 0) return false;
    uint8_t actual_flag = (uint8_t)(flag | GB_SESSION_FLAG_ENCRYPTED);
    if (!gb_session_plain_flag_valid(actual_flag)) return false;
    if ((actual_flag & GB_SESSION_FLAG_HAS_SRC_DID) && !src_did) return false;
    if ((actual_flag & GB_SESSION_FLAG_HAS_DST_DID) && !dst_did) return false;
    uint8_t header[4 + 2 * GB_SESSION_DID_LENGTH];
    size_t header_len = 0;
    header[header_len++] = (uint8_t)(msg_id & 0xFFu);
    header[header_len++] = (uint8_t)((msg_id >> 8) & 0xFFu);
    header[header_len++] = (uint8_t)((msg_id >> 16) & 0xFFu);
    header[header_len++] = (uint8_t)((msg_id >> 24) & 0xFFu);
    uint8_t aad[2 * GB_SESSION_DID_LENGTH];
    size_t aad_len = 0;
    if (actual_flag & GB_SESSION_FLAG_HAS_SRC_DID) {
        memcpy(header + header_len, src_did, GB_SESSION_DID_LENGTH);
        header_len += GB_SESSION_DID_LENGTH;
        memcpy(aad + aad_len, src_did, GB_SESSION_DID_LENGTH);
        aad_len += GB_SESSION_DID_LENGTH;
    }
    if (actual_flag & GB_SESSION_FLAG_HAS_DST_DID) {
        memcpy(header + header_len, dst_did, GB_SESSION_DID_LENGTH);
        header_len += GB_SESSION_DID_LENGTH;
        memcpy(aad + aad_len, dst_did, GB_SESSION_DID_LENGTH);
        aad_len += GB_SESSION_DID_LENGTH;
    }
    uint8_t nonce[12];
    gb_session_nonce(cipher->local_direction, actual_flag,
                     cipher->peer_session_id, msg_id, nonce);
    uint8_t mic_length = session_mic_length(cipher);
    gb_buf ciphertext;
    gb_buf_init(&ciphertext);
    bool ok = gb_buf_reserve(&ciphertext, plaintext_len + mic_length);
    size_t sealed_len = 0;
    if (ok) {
        ok = gb_aes_ccm_seal(cipher->session_key, nonce, 12, aad, aad_len,
                             plaintext, plaintext_len, mic_length,
                             ciphertext.data, &sealed_len);
        if (ok) ciphertext.len = sealed_len;
    }
    uint8_t obfuscated[4 + 2 * GB_SESSION_DID_LENGTH];
    if (ok) {
        xor_header(cipher->obfuscation_key, header, header_len,
                   ciphertext.data, ciphertext.len, obfuscated);
        ok = gb_buf_append_byte(out, actual_flag) &&
             gb_buf_append_u16_le(out, cipher->peer_session_id) &&
             gb_buf_append(out, obfuscated, header_len) &&
             gb_buf_append(out, ciphertext.data, ciphertext.len);
    }
    gb_buf_free(&ciphertext);
    return ok;
}

gb_session_open_result gb_session_open(const gb_session_cipher *cipher,
                                       const uint8_t *wire, size_t wire_len,
                                       gb_session_frame *out)
{
    gb_session_envelope envelope;
    if (!gb_session_parse_encrypted_envelope(wire, wire_len, &envelope))
        return GB_SESSION_OPEN_INVALID;
    if (envelope.session_id != cipher->local_session_id)
        return GB_SESSION_OPEN_UNKNOWN_SESSION;

    uint8_t header[4 + 2 * GB_SESSION_DID_LENGTH];
    if (envelope.header_len > sizeof(header)) return GB_SESSION_OPEN_INVALID;
    xor_header(cipher->obfuscation_key, envelope.message_header, envelope.header_len,
               envelope.cipher_and_mic, envelope.cipher_len, header);

    uint32_t msg_id = (uint32_t)header[0] | ((uint32_t)header[1] << 8) |
                      ((uint32_t)header[2] << 16) | ((uint32_t)header[3] << 24);
    size_t offset = 4;
    bool has_src = (envelope.flag & GB_SESSION_FLAG_HAS_SRC_DID) != 0;
    bool has_dst = (envelope.flag & GB_SESSION_FLAG_HAS_DST_DID) != 0;
    uint8_t src[GB_SESSION_DID_LENGTH];
    uint8_t dst[GB_SESSION_DID_LENGTH];
    uint8_t aad[2 * GB_SESSION_DID_LENGTH];
    size_t aad_len = 0;
    if (has_src) {
        memcpy(src, header + offset, GB_SESSION_DID_LENGTH);
        offset += GB_SESSION_DID_LENGTH;
        memcpy(aad + aad_len, src, GB_SESSION_DID_LENGTH);
        aad_len += GB_SESSION_DID_LENGTH;
    }
    if (has_dst) {
        memcpy(dst, header + offset, GB_SESSION_DID_LENGTH);
        offset += GB_SESSION_DID_LENGTH;
        memcpy(aad + aad_len, dst, GB_SESSION_DID_LENGTH);
        aad_len += GB_SESSION_DID_LENGTH;
    }
    uint8_t peer_direction = cipher->local_direction == 0 ? 1 : 0;
    uint8_t nonce[12];
    gb_session_nonce(peer_direction, envelope.flag, envelope.session_id, msg_id, nonce);
    uint8_t mic_length = session_mic_length(cipher);
    if (envelope.cipher_len < mic_length)
        return GB_SESSION_OPEN_AUTH_FAILED;
    /* Avoid a fixed 64 KiB stack buffer on MCUs: decrypt in place into a
     * dynamically sized buffer sized to the ciphertext. */
    size_t plain_cap = envelope.cipher_len - mic_length;
    uint8_t *plain = NULL;
    if (plain_cap > 0) {
        plain = (uint8_t *)malloc(plain_cap);
        if (!plain) return GB_SESSION_OPEN_INVALID;
    }
    size_t plain_len = 0;
    bool opened = gb_aes_ccm_open(cipher->session_key, nonce, 12, aad, aad_len,
                                  envelope.cipher_and_mic, envelope.cipher_len,
                                  mic_length, plain, &plain_len);
    if (!opened) {
        free(plain);
        return GB_SESSION_OPEN_AUTH_FAILED;
    }
    if (msg_id == 0) {
        free(plain);
        return GB_SESSION_OPEN_INVALID;
    }
    gb_session_frame_init(out);
    out->flag = envelope.flag;
    out->session_id = envelope.session_id;
    out->msg_id = msg_id;
    out->has_src_did = has_src;
    if (has_src) memcpy(out->src_did, src, GB_SESSION_DID_LENGTH);
    out->has_dst_did = has_dst;
    if (has_dst) memcpy(out->dst_did, dst, GB_SESSION_DID_LENGTH);
    bool stored = plain_len == 0 || gb_buf_append(&out->payload, plain, plain_len);
    free(plain);
    if (!stored) {
        gb_session_frame_free(out);
        return GB_SESSION_OPEN_INVALID;
    }
    return GB_SESSION_OPEN_OK;
}
