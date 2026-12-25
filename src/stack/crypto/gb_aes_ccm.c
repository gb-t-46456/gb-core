#include "gb_crypto_internal.h"

#include <string.h>

static const uint8_t gb_aes_sbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5,
    0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0,
    0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc,
    0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a,
    0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0,
    0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b,
    0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85,
    0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5,
    0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17,
    0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88,
    0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c,
    0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9,
    0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6,
    0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e,
    0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94,
    0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68,
    0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

static const uint8_t gb_aes_rcon[10] = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36
};

static uint8_t gb_aes_xtime(uint8_t value)
{
    uint8_t high = (uint8_t)(value & 0x80U);
    uint8_t shifted = (uint8_t)(value << 1);
    return high != 0 ? (uint8_t)(shifted ^ 0x1BU) : shifted;
}

void gb_aes128_init(gb_aes128_ctx *ctx, const uint8_t key[16])
{
    size_t i, j;

    memcpy(ctx->round_keys, key, 16);
    for (i = 4; i < 44; i++) {
        uint8_t temp[4];
        const uint8_t *prev = ctx->round_keys + (i - 1) * 4;
        memcpy(temp, prev, sizeof(temp));
        if (i % 4 == 0) {
            uint8_t first = temp[0];
            temp[0] = gb_aes_sbox[temp[1]];
            temp[1] = gb_aes_sbox[temp[2]];
            temp[2] = gb_aes_sbox[temp[3]];
            temp[3] = gb_aes_sbox[first];
            temp[0] = (uint8_t)(temp[0] ^ gb_aes_rcon[i / 4 - 1]);
        }
        for (j = 0; j < 4; j++) {
            ctx->round_keys[i * 4 + j] =
                (uint8_t)(ctx->round_keys[(i - 4) * 4 + j] ^ temp[j]);
        }
    }
}

void gb_aes128_encrypt_block(const gb_aes128_ctx *ctx,
                             const uint8_t in[16], uint8_t out[16])
{
    uint8_t state[16];
    size_t i, round;

    for (i = 0; i < 16; i++) {
        state[i] = (uint8_t)(in[i] ^ ctx->round_keys[i]);
    }

    for (round = 1; round <= 10; round++) {
        uint8_t temp[16];

        for (i = 0; i < 16; i++) {
            state[i] = gb_aes_sbox[state[i]];
        }

        /* ShiftRows: row r is rotated left by r positions. */
        memcpy(temp, state, sizeof(temp));
        for (i = 0; i < 4; i++) {
            state[4 * i + 0] = temp[4 * ((i + 0) % 4) + 0];
            state[4 * i + 1] = temp[4 * ((i + 1) % 4) + 1];
            state[4 * i + 2] = temp[4 * ((i + 2) % 4) + 2];
            state[4 * i + 3] = temp[4 * ((i + 3) % 4) + 3];
        }

        if (round != 10) {
            for (i = 0; i < 4; i++) {
                size_t off = i * 4;
                uint8_t a0 = state[off];
                uint8_t a1 = state[off + 1];
                uint8_t a2 = state[off + 2];
                uint8_t a3 = state[off + 3];
                uint8_t sum = (uint8_t)(a0 ^ a1 ^ a2 ^ a3);
                state[off] = (uint8_t)(a0 ^ sum ^ gb_aes_xtime((uint8_t)(a0 ^ a1)));
                state[off + 1] = (uint8_t)(a1 ^ sum ^ gb_aes_xtime((uint8_t)(a1 ^ a2)));
                state[off + 2] = (uint8_t)(a2 ^ sum ^ gb_aes_xtime((uint8_t)(a2 ^ a3)));
                state[off + 3] = (uint8_t)(a3 ^ sum ^ gb_aes_xtime((uint8_t)(a3 ^ a0)));
            }
        }

        for (i = 0; i < 16; i++) {
            state[i] = (uint8_t)(state[i] ^ ctx->round_keys[round * 16 + i]);
        }
    }

    memcpy(out, state, 16);
}

void gb_aes128_ecb_encrypt_block(const uint8_t key[16],
                                 const uint8_t in[16], uint8_t out[16])
{
    gb_aes128_ctx ctx;
    if (key == NULL || in == NULL || out == NULL) {
        return;
    }
    gb_aes128_init(&ctx, key);
    gb_aes128_encrypt_block(&ctx, in, out);
}

/* ------------------------------------------------------------------------- */
/* AES-CCM (RFC 3610)                                                         */
/* ------------------------------------------------------------------------- */

typedef struct gb_ccm_mac_ctx {
    const gb_aes128_ctx *aes;
    uint8_t mac[16];
    uint8_t block[16];
    size_t used;
} gb_ccm_mac_ctx;

static bool gb_ccm_parameters_valid(size_t nonce_len, uint8_t mic_len,
                                    size_t plain_len)
{
    size_t l_field;

    if (nonce_len < 7 || nonce_len > 13) {
        return false;
    }
    switch (mic_len) {
    case 4:
    case 6:
    case 8:
    case 10:
    case 12:
    case 14:
    case 16:
        break;
    default:
        return false;
    }
    l_field = 15 - nonce_len;
    if (l_field < 8) {
        uint64_t limit = (uint64_t)1 << (8U * (unsigned int)l_field);
        if ((uint64_t)plain_len >= limit) {
            return false;
        }
    }
    return true;
}

static void gb_ccm_build_b0(uint8_t b0[16], const uint8_t *nonce,
                            size_t nonce_len, size_t plain_len,
                            bool has_aad, uint8_t mic_len)
{
    uint8_t l_field = (uint8_t)(15 - nonce_len);
    uint8_t flags = 0;
    uint64_t length = (uint64_t)plain_len;
    size_t i;

    if (has_aad) {
        flags = (uint8_t)(flags | 0x40U);
    }
    flags = (uint8_t)(flags | (uint8_t)(((unsigned int)(mic_len - 2U) / 2U) << 3));
    flags = (uint8_t)(flags | (uint8_t)(l_field - 1U));

    memset(b0, 0, 16);
    b0[0] = flags;
    memcpy(b0 + 1, nonce, nonce_len);
    for (i = 0; i < l_field; i++) {
        b0[15 - i] = (uint8_t)length;
        length >>= 8;
    }
}

static void gb_ccm_build_ctr(uint8_t block[16], const uint8_t *nonce,
                             size_t nonce_len, uint64_t index)
{
    uint8_t l_field = (uint8_t)(15 - nonce_len);
    size_t i;

    memset(block, 0, 16);
    block[0] = (uint8_t)(l_field - 1U);
    memcpy(block + 1, nonce, nonce_len);
    for (i = 0; i < l_field; i++) {
        block[15 - i] = (uint8_t)index;
        index >>= 8;
    }
}

static size_t gb_ccm_build_aad_header(size_t aad_len, uint8_t hdr[10])
{
    if (aad_len < 0xFF00U) {
        hdr[0] = (uint8_t)(aad_len >> 8);
        hdr[1] = (uint8_t)aad_len;
        return 2;
    }
    if ((uint64_t)aad_len <= 0xFFFFFFFFULL) {
        uint64_t value = (uint64_t)aad_len;
        hdr[0] = 0xFFU;
        hdr[1] = 0xFEU;
        hdr[2] = (uint8_t)(value >> 24);
        hdr[3] = (uint8_t)(value >> 16);
        hdr[4] = (uint8_t)(value >> 8);
        hdr[5] = (uint8_t)value;
        return 6;
    }
    {
        uint64_t value = (uint64_t)aad_len;
        size_t i;
        hdr[0] = 0xFFU;
        hdr[1] = 0xFFU;
        for (i = 0; i < 8; i++) {
            hdr[2 + i] = (uint8_t)(value >> (56U - 8U * (unsigned int)i));
        }
        return 10;
    }
}

static void gb_ccm_mac_flush(gb_ccm_mac_ctx *ctx)
{
    size_t i;
    for (i = 0; i < 16; i++) {
        ctx->mac[i] = (uint8_t)(ctx->mac[i] ^ ctx->block[i]);
    }
    gb_aes128_encrypt_block(ctx->aes, ctx->mac, ctx->mac);
    memset(ctx->block, 0, sizeof(ctx->block));
    ctx->used = 0;
}

static void gb_ccm_mac_init(gb_ccm_mac_ctx *ctx, const gb_aes128_ctx *aes,
                            const uint8_t b0[16])
{
    ctx->aes = aes;
    memcpy(ctx->mac, b0, 16);
    gb_aes128_encrypt_block(aes, ctx->mac, ctx->mac);
    memset(ctx->block, 0, sizeof(ctx->block));
    ctx->used = 0;
}

static void gb_ccm_mac_update(gb_ccm_mac_ctx *ctx, const uint8_t *data,
                              size_t len)
{
    while (len > 0) {
        size_t space = 16 - ctx->used;
        size_t take = len < space ? len : space;
        memcpy(ctx->block + ctx->used, data, take);
        ctx->used += take;
        data += take;
        len -= take;
        if (ctx->used == 16) {
            gb_ccm_mac_flush(ctx);
        }
    }
}

static void gb_ccm_mac_pad(gb_ccm_mac_ctx *ctx)
{
    if (ctx->used != 0) {
        gb_ccm_mac_flush(ctx);
    }
}

static void gb_ccm_mac_final(gb_ccm_mac_ctx *ctx, uint8_t out[16])
{
    gb_ccm_mac_pad(ctx);
    memcpy(out, ctx->mac, 16);
}

static void gb_ccm_mac_feed_aad(gb_ccm_mac_ctx *ctx, const uint8_t *aad,
                                size_t aad_len)
{
    uint8_t hdr[10];
    size_t hdr_len;

    if (aad_len == 0) {
        return;
    }
    hdr_len = gb_ccm_build_aad_header(aad_len, hdr);
    gb_ccm_mac_update(ctx, hdr, hdr_len);
    gb_ccm_mac_update(ctx, aad, aad_len);
    gb_ccm_mac_pad(ctx);
}

bool gb_aes_ccm_seal(const uint8_t key[16],
                     const uint8_t *nonce, size_t nonce_len,
                     const uint8_t *aad, size_t aad_len,
                     const uint8_t *plain, size_t plain_len,
                     uint8_t mic_len,
                     uint8_t *out, size_t *out_len)
{
    gb_aes128_ctx aes;
    gb_ccm_mac_ctx mac;
    uint8_t b0[16];
    uint8_t s0[16];
    uint8_t ctr[16];
    uint8_t mac_tag[16];
    size_t total_len;
    size_t offset;
    uint64_t counter;
    size_t i;

    if (key == NULL || nonce == NULL || out_len == NULL) {
        return false;
    }
    if (plain_len > 0 && plain == NULL) {
        return false;
    }
    if (aad_len > 0 && aad == NULL) {
        return false;
    }
    if (!gb_ccm_parameters_valid(nonce_len, mic_len, plain_len)) {
        return false;
    }
    if (plain_len > SIZE_MAX - (size_t)mic_len) {
        return false;
    }
    total_len = plain_len + (size_t)mic_len;
    if (total_len > 0 && out == NULL) {
        return false;
    }
    *out_len = 0;

    gb_aes128_init(&aes, key);

    gb_ccm_build_b0(b0, nonce, nonce_len, plain_len, aad_len > 0, mic_len);
    gb_ccm_mac_init(&mac, &aes, b0);
    gb_ccm_mac_feed_aad(&mac, aad, aad_len);
    if (plain_len > 0) {
        gb_ccm_mac_update(&mac, plain, plain_len);
    }
    gb_ccm_mac_final(&mac, mac_tag);

    gb_ccm_build_ctr(ctr, nonce, nonce_len, 0);
    gb_aes128_encrypt_block(&aes, ctr, s0);

    offset = 0;
    counter = 1;
    while (offset < plain_len) {
        uint8_t keystream[16];
        size_t chunk = plain_len - offset;
        if (chunk > 16) {
            chunk = 16;
        }
        gb_ccm_build_ctr(ctr, nonce, nonce_len, counter);
        gb_aes128_encrypt_block(&aes, ctr, keystream);
        for (i = 0; i < chunk; i++) {
            out[offset + i] = (uint8_t)(plain[offset + i] ^ keystream[i]);
        }
        offset += chunk;
        counter++;
    }

    for (i = 0; i < (size_t)mic_len; i++) {
        out[plain_len + i] = (uint8_t)(mac_tag[i] ^ s0[i]);
    }
    *out_len = total_len;
    return true;
}

bool gb_aes_ccm_open(const uint8_t key[16],
                     const uint8_t *nonce, size_t nonce_len,
                     const uint8_t *aad, size_t aad_len,
                     const uint8_t *data, size_t data_len,
                     uint8_t mic_len,
                     uint8_t *out, size_t *out_len)
{
    gb_aes128_ctx aes;
    gb_ccm_mac_ctx mac;
    uint8_t b0[16];
    uint8_t s0[16];
    uint8_t ctr[16];
    uint8_t mac_tag[16];
    uint8_t expected_tag[16];
    const uint8_t *cipher;
    const uint8_t *tag;
    size_t plain_len;
    size_t offset;
    uint64_t counter;
    size_t i;

    if (key == NULL || nonce == NULL || out_len == NULL) {
        return false;
    }
    if (data == NULL || data_len < (size_t)mic_len) {
        return false;
    }
    if (aad_len > 0 && aad == NULL) {
        return false;
    }
    plain_len = data_len - (size_t)mic_len;
    if (!gb_ccm_parameters_valid(nonce_len, mic_len, plain_len)) {
        return false;
    }
    if (plain_len > 0 && out == NULL) {
        return false;
    }
    *out_len = 0;

    cipher = data;
    tag = data + plain_len;
    gb_aes128_init(&aes, key);

    gb_ccm_build_b0(b0, nonce, nonce_len, plain_len, aad_len > 0, mic_len);
    gb_ccm_mac_init(&mac, &aes, b0);
    gb_ccm_mac_feed_aad(&mac, aad, aad_len);

    /* CBC-MAC over the decrypted plaintext, without writing to `out`. */
    offset = 0;
    counter = 1;
    while (offset < plain_len) {
        uint8_t keystream[16];
        uint8_t block[16];
        size_t chunk = plain_len - offset;
        if (chunk > 16) {
            chunk = 16;
        }
        gb_ccm_build_ctr(ctr, nonce, nonce_len, counter);
        gb_aes128_encrypt_block(&aes, ctr, keystream);
        memset(block, 0, sizeof(block));
        for (i = 0; i < chunk; i++) {
            block[i] = (uint8_t)(cipher[offset + i] ^ keystream[i]);
        }
        gb_ccm_mac_update(&mac, block, sizeof(block));
        offset += chunk;
        counter++;
    }
    gb_ccm_mac_final(&mac, mac_tag);

    gb_ccm_build_ctr(ctr, nonce, nonce_len, 0);
    gb_aes128_encrypt_block(&aes, ctr, s0);
    memset(expected_tag, 0, sizeof(expected_tag));
    for (i = 0; i < (size_t)mic_len; i++) {
        expected_tag[i] = (uint8_t)(mac_tag[i] ^ s0[i]);
    }
    if (!gb_ct_equal(expected_tag, tag, (size_t)mic_len)) {
        return false;
    }

    offset = 0;
    counter = 1;
    while (offset < plain_len) {
        uint8_t keystream[16];
        size_t chunk = plain_len - offset;
        if (chunk > 16) {
            chunk = 16;
        }
        gb_ccm_build_ctr(ctr, nonce, nonce_len, counter);
        gb_aes128_encrypt_block(&aes, ctr, keystream);
        for (i = 0; i < chunk; i++) {
            out[offset + i] = (uint8_t)(cipher[offset + i] ^ keystream[i]);
        }
        offset += chunk;
        counter++;
    }
    *out_len = plain_len;
    return true;
}
