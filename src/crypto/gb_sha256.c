#include "gb_crypto_internal.h"

#include <string.h>

static const uint32_t gb_sha256_k[64] = {
    0x428A2F98U, 0x71374491U, 0xB5C0FBCFU, 0xE9B5DBA5U,
    0x3956C25BU, 0x59F111F1U, 0x923F82A4U, 0xAB1C5ED5U,
    0xD807AA98U, 0x12835B01U, 0x243185BEU, 0x550C7DC3U,
    0x72BE5D74U, 0x80DEB1FEU, 0x9BDC06A7U, 0xC19BF174U,
    0xE49B69C1U, 0xEFBE4786U, 0x0FC19DC6U, 0x240CA1CCU,
    0x2DE92C6FU, 0x4A7484AAU, 0x5CB0A9DCU, 0x76F988DAU,
    0x983E5152U, 0xA831C66DU, 0xB00327C8U, 0xBF597FC7U,
    0xC6E00BF3U, 0xD5A79147U, 0x06CA6351U, 0x14292967U,
    0x27B70A85U, 0x2E1B2138U, 0x4D2C6DFCU, 0x53380D13U,
    0x650A7354U, 0x766A0ABBU, 0x81C2C92EU, 0x92722C85U,
    0xA2BFE8A1U, 0xA81A664BU, 0xC24B8B70U, 0xC76C51A3U,
    0xD192E819U, 0xD6990624U, 0xF40E3585U, 0x106AA070U,
    0x19A4C116U, 0x1E376C08U, 0x2748774CU, 0x34B0BCB5U,
    0x391C0CB3U, 0x4ED8AA4AU, 0x5B9CCA4FU, 0x682E6FF3U,
    0x748F82EEU, 0x78A5636FU, 0x84C87814U, 0x8CC70208U,
    0x90BEFFFAU, 0xA4506CEBU, 0xBEF9A3F7U, 0xC67178F2U
};

static uint32_t gb_sha256_rotr(uint32_t value, unsigned int count)
{
    return (value >> count) | (value << (32U - count));
}

static void gb_sha256_transform(gb_sha256_ctx *ctx, const uint8_t block[64])
{
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t i;

    for (i = 0; i < 16; i++) {
        size_t off = i * 4;
        w[i] = ((uint32_t)block[off] << 24) |
               ((uint32_t)block[off + 1] << 16) |
               ((uint32_t)block[off + 2] << 8) |
               (uint32_t)block[off + 3];
    }
    for (i = 16; i < 64; i++) {
        uint32_t s0 = gb_sha256_rotr(w[i - 15], 7) ^
                      gb_sha256_rotr(w[i - 15], 18) ^
                      (w[i - 15] >> 3);
        uint32_t s1 = gb_sha256_rotr(w[i - 2], 17) ^
                      gb_sha256_rotr(w[i - 2], 19) ^
                      (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];
    f = ctx->state[5];
    g = ctx->state[6];
    h = ctx->state[7];

    for (i = 0; i < 64; i++) {
        uint32_t s1 = gb_sha256_rotr(e, 6) ^ gb_sha256_rotr(e, 11) ^
                      gb_sha256_rotr(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + s1 + ch + gb_sha256_k[i] + w[i];
        uint32_t s0 = gb_sha256_rotr(a, 2) ^ gb_sha256_rotr(a, 13) ^
                      gb_sha256_rotr(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = s0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
    ctx->state[5] += f;
    ctx->state[6] += g;
    ctx->state[7] += h;
}

void gb_sha256_init(gb_sha256_ctx *ctx)
{
    ctx->state[0] = 0x6A09E667U;
    ctx->state[1] = 0xBB67AE85U;
    ctx->state[2] = 0x3C6EF372U;
    ctx->state[3] = 0xA54FF53AU;
    ctx->state[4] = 0x510E527FU;
    ctx->state[5] = 0x9B05688CU;
    ctx->state[6] = 0x1F83D9ABU;
    ctx->state[7] = 0x5BE0CD19U;
    ctx->total_len = 0;
    ctx->buffer_len = 0;
}

void gb_sha256_update(gb_sha256_ctx *ctx, const uint8_t *data, size_t len)
{
    if (data == NULL || len == 0) {
        return;
    }

    ctx->total_len += (uint64_t)len;

    if (ctx->buffer_len > 0) {
        size_t need = 64 - ctx->buffer_len;
        size_t take = len < need ? len : need;
        memcpy(ctx->buffer + ctx->buffer_len, data, take);
        ctx->buffer_len += take;
        data += take;
        len -= take;
        if (ctx->buffer_len == 64) {
            gb_sha256_transform(ctx, ctx->buffer);
            ctx->buffer_len = 0;
        }
    }

    while (len >= 64) {
        gb_sha256_transform(ctx, data);
        data += 64;
        len -= 64;
    }

    if (len > 0) {
        memcpy(ctx->buffer, data, len);
        ctx->buffer_len = len;
    }
}

void gb_sha256_final(gb_sha256_ctx *ctx, uint8_t out[GB_SHA256_SIZE])
{
    uint64_t bit_len = ctx->total_len * 8ULL;
    size_t i = ctx->buffer_len;

    ctx->buffer[i++] = 0x80U;
    if (i > 56) {
        while (i < 64) {
            ctx->buffer[i++] = 0;
        }
        gb_sha256_transform(ctx, ctx->buffer);
        i = 0;
    }
    while (i < 56) {
        ctx->buffer[i++] = 0;
    }
    for (i = 0; i < 8; i++) {
        ctx->buffer[56 + i] = (uint8_t)(bit_len >> (56U - 8U * (unsigned int)i));
    }
    gb_sha256_transform(ctx, ctx->buffer);

    for (i = 0; i < 8; i++) {
        uint32_t word = ctx->state[i];
        out[i * 4] = (uint8_t)(word >> 24);
        out[i * 4 + 1] = (uint8_t)(word >> 16);
        out[i * 4 + 2] = (uint8_t)(word >> 8);
        out[i * 4 + 3] = (uint8_t)word;
    }
}

void gb_sha256(const uint8_t *data, size_t len, uint8_t out[GB_SHA256_SIZE])
{
    gb_sha256_ctx ctx;
    if (out == NULL) {
        return;
    }
    gb_sha256_init(&ctx);
    gb_sha256_update(&ctx, data, len);
    gb_sha256_final(&ctx, out);
}

void gb_hmac_sha256_init(gb_hmac_sha256_ctx *ctx,
                         const uint8_t *key, size_t key_len)
{
    uint8_t key_block[64];
    uint8_t ipad[64];
    size_t i;

    memset(key_block, 0, sizeof(key_block));
    if (key != NULL && key_len > 0) {
        if (key_len > 64) {
            gb_sha256(key, key_len, key_block);
        } else {
            memcpy(key_block, key, key_len);
        }
    }
    for (i = 0; i < 64; i++) {
        ipad[i] = (uint8_t)(key_block[i] ^ 0x36U);
        ctx->opad[i] = (uint8_t)(key_block[i] ^ 0x5CU);
    }
    gb_sha256_init(&ctx->inner);
    gb_sha256_update(&ctx->inner, ipad, sizeof(ipad));
}

void gb_hmac_sha256_update(gb_hmac_sha256_ctx *ctx,
                           const uint8_t *data, size_t len)
{
    gb_sha256_update(&ctx->inner, data, len);
}

void gb_hmac_sha256_final(gb_hmac_sha256_ctx *ctx,
                          uint8_t out[GB_SHA256_SIZE])
{
    uint8_t inner_hash[GB_SHA256_SIZE];
    gb_sha256_ctx outer;

    gb_sha256_final(&ctx->inner, inner_hash);
    gb_sha256_init(&outer);
    gb_sha256_update(&outer, ctx->opad, sizeof(ctx->opad));
    gb_sha256_update(&outer, inner_hash, sizeof(inner_hash));
    gb_sha256_final(&outer, out);
}

void gb_hmac_sha256(const uint8_t *key, size_t key_len,
                    const uint8_t *msg, size_t msg_len,
                    uint8_t out[GB_SHA256_SIZE])
{
    gb_hmac_sha256_ctx ctx;
    if (out == NULL) {
        return;
    }
    if (key == NULL && key_len > 0) {
        return;
    }
    if (msg == NULL && msg_len > 0) {
        return;
    }
    gb_hmac_sha256_init(&ctx, key, key_len);
    gb_hmac_sha256_update(&ctx, msg, msg_len);
    gb_hmac_sha256_final(&ctx, out);
}

void gb_hkdf_sha256(const uint8_t *ikm, size_t ikm_len,
                    const uint8_t *salt, size_t salt_len,
                    const uint8_t *info, size_t info_len,
                    uint8_t *out, size_t out_len)
{
    static const uint8_t zero_salt[GB_SHA256_SIZE] = { 0 };
    uint8_t prk[GB_SHA256_SIZE];
    uint8_t previous[GB_SHA256_SIZE];
    size_t previous_len = 0;
    size_t written = 0;
    uint8_t counter = 1;

    if (out == NULL || out_len == 0) {
        return;
    }
    if (out_len > (size_t)255 * (size_t)GB_SHA256_SIZE) {
        return;
    }
    if ((ikm == NULL && ikm_len > 0) || (salt == NULL && salt_len > 0) ||
        (info == NULL && info_len > 0)) {
        return;
    }

    if (salt_len == 0) {
        gb_hmac_sha256(zero_salt, sizeof(zero_salt), ikm, ikm_len, prk);
    } else {
        gb_hmac_sha256(salt, salt_len, ikm, ikm_len, prk);
    }

    while (written < out_len) {
        gb_hmac_sha256_ctx ctx;
        uint8_t block[GB_SHA256_SIZE];
        size_t take;

        gb_hmac_sha256_init(&ctx, prk, sizeof(prk));
        if (previous_len > 0) {
            gb_hmac_sha256_update(&ctx, previous, previous_len);
        }
        if (info_len > 0) {
            gb_hmac_sha256_update(&ctx, info, info_len);
        }
        gb_hmac_sha256_update(&ctx, &counter, 1);
        gb_hmac_sha256_final(&ctx, block);

        take = out_len - written;
        if (take > sizeof(block)) {
            take = sizeof(block);
        }
        memcpy(out + written, block, take);
        written += take;

        memcpy(previous, block, sizeof(block));
        previous_len = sizeof(block);
        counter = (uint8_t)(counter + 1U);
    }
}

void gb_pbkdf2_hmac_sha256(const uint8_t *password, size_t password_len,
                           const uint8_t *salt, size_t salt_len,
                           uint32_t iterations,
                           uint8_t *out, size_t out_len)
{
    uint8_t u[GB_SHA256_SIZE];
    uint8_t t[GB_SHA256_SIZE];
    size_t written = 0;
    uint64_t block_index = 1;

    if (out == NULL || out_len == 0 || iterations == 0) {
        return;
    }
    if ((password == NULL && password_len > 0) ||
        (salt == NULL && salt_len > 0)) {
        return;
    }

    while (written < out_len) {
        gb_hmac_sha256_ctx ctx;
        uint8_t index_be[4];
        size_t take;
        size_t i;
        uint32_t iter;

        if (block_index > 0xFFFFFFFFULL) {
            return;
        }
        index_be[0] = (uint8_t)(block_index >> 24);
        index_be[1] = (uint8_t)(block_index >> 16);
        index_be[2] = (uint8_t)(block_index >> 8);
        index_be[3] = (uint8_t)block_index;

        gb_hmac_sha256_init(&ctx, password, password_len);
        if (salt_len > 0) {
            gb_hmac_sha256_update(&ctx, salt, salt_len);
        }
        gb_hmac_sha256_update(&ctx, index_be, sizeof(index_be));
        gb_hmac_sha256_final(&ctx, u);
        memcpy(t, u, sizeof(t));

        for (iter = 1; iter < iterations; iter++) {
            gb_hmac_sha256_init(&ctx, password, password_len);
            gb_hmac_sha256_update(&ctx, u, sizeof(u));
            gb_hmac_sha256_final(&ctx, u);
            for (i = 0; i < sizeof(t); i++) {
                t[i] = (uint8_t)(t[i] ^ u[i]);
            }
        }

        take = out_len - written;
        if (take > sizeof(t)) {
            take = sizeof(t);
        }
        memcpy(out + written, t, take);
        written += take;
        block_index++;
    }
}

bool gb_ct_equal(const uint8_t *a, const uint8_t *b, size_t len)
{
    uint8_t diff = 0;
    size_t i;

    if (len == 0) {
        return true;
    }
    if (a == NULL || b == NULL) {
        return false;
    }
    for (i = 0; i < len; i++) {
        diff = (uint8_t)(diff | (uint8_t)(a[i] ^ b[i]));
    }
    return diff == 0;
}
