#ifndef GBCORE_GB_CRYPTO_INTERNAL_H
#define GBCORE_GB_CRYPTO_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gbcore/stack/crypto/gb_crypto.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------------- */
/* SHA-256 / HMAC-SHA256 streaming contexts                                   */
/* ------------------------------------------------------------------------- */

typedef struct gb_sha256_ctx {
    uint32_t state[8];
    uint64_t total_len;
    uint8_t buffer[64];
    size_t buffer_len;
} gb_sha256_ctx;

void gb_sha256_init(gb_sha256_ctx *ctx);
void gb_sha256_update(gb_sha256_ctx *ctx, const uint8_t *data, size_t len);
void gb_sha256_final(gb_sha256_ctx *ctx, uint8_t out[GB_SHA256_SIZE]);

typedef struct gb_hmac_sha256_ctx {
    gb_sha256_ctx inner;
    uint8_t opad[64];
} gb_hmac_sha256_ctx;

void gb_hmac_sha256_init(gb_hmac_sha256_ctx *ctx,
                         const uint8_t *key, size_t key_len);
void gb_hmac_sha256_update(gb_hmac_sha256_ctx *ctx,
                           const uint8_t *data, size_t len);
void gb_hmac_sha256_final(gb_hmac_sha256_ctx *ctx,
                          uint8_t out[GB_SHA256_SIZE]);

/* ------------------------------------------------------------------------- */
/* AES-128                                                                    */
/* ------------------------------------------------------------------------- */

typedef struct gb_aes128_ctx {
    uint8_t round_keys[176];
} gb_aes128_ctx;

void gb_aes128_init(gb_aes128_ctx *ctx, const uint8_t key[16]);
void gb_aes128_encrypt_block(const gb_aes128_ctx *ctx,
                             const uint8_t in[16], uint8_t out[16]);

/* ------------------------------------------------------------------------- */
/* P-256 internal arithmetic                                                  */
/* ------------------------------------------------------------------------- */

/* Field elements are stored as 8 little-endian 32-bit limbs. */
typedef struct gb_fe {
    uint32_t w[8];
} gb_fe;

typedef struct gb_p256_jacobian {
    gb_fe x;
    gb_fe y;
    gb_fe z;
} gb_p256_jacobian;

/* Curve constants in affine big-endian byte form. */
extern const gb_p256_point gb_p256_generator_point;
extern const gb_p256_point gb_p256_spake_m_point;
extern const gb_p256_point gb_p256_spake_n_point;

/* Field (mod p) arithmetic. */
void gb_p256_fe_from_be(const uint8_t in[32], gb_fe *out);
void gb_p256_fe_to_be(const gb_fe *in, uint8_t out[32]);
bool gb_p256_fe_is_zero(const gb_fe *a);
bool gb_p256_fe_is_odd(const gb_fe *a);
bool gb_p256_fe_equal(const gb_fe *a, const gb_fe *b);
void gb_p256_fe_add(const gb_fe *a, const gb_fe *b, gb_fe *out);
void gb_p256_fe_sub(const gb_fe *a, const gb_fe *b, gb_fe *out);
void gb_p256_fe_neg(const gb_fe *a, gb_fe *out);
void gb_p256_fe_mul(const gb_fe *a, const gb_fe *b, gb_fe *out);
void gb_p256_fe_sqr(const gb_fe *a, gb_fe *out);
void gb_p256_fe_inv(const gb_fe *a, gb_fe *out);

/* Group arithmetic (Jacobian coordinates; z == 0 is infinity). */
void gb_p256_jac_infinity(gb_p256_jacobian *out);
bool gb_p256_jac_is_infinity(const gb_p256_jacobian *p);
void gb_p256_jac_double(const gb_p256_jacobian *p, gb_p256_jacobian *out);
void gb_p256_jac_add(const gb_p256_jacobian *a, const gb_p256_jacobian *b,
                     gb_p256_jacobian *out);
void gb_p256_jac_sub(const gb_p256_jacobian *a, const gb_p256_jacobian *b,
                     gb_p256_jacobian *out);
void gb_p256_jac_mul_fe(const gb_p256_jacobian *p, const gb_fe *scalar,
                        gb_p256_jacobian *out);
void gb_p256_jac_mul_bytes(const gb_p256_jacobian *p, const uint8_t scalar[32],
                           gb_p256_jacobian *out);
bool gb_p256_jac_to_point(const gb_p256_jacobian *p, gb_p256_point *out);
void gb_p256_point_to_jac(const gb_p256_point *p, gb_p256_jacobian *out);

/* Internal scalar helpers modulo the group order. */
void gb_p256_order_reduce_once(const gb_fe *in, gb_fe *out);
void gb_p256_order_add_fn(const gb_fe *a, const gb_fe *b, gb_fe *out);
void gb_p256_order_mul_fn(const gb_fe *a, const gb_fe *b, gb_fe *out);
void gb_p256_order_inv_fn(const gb_fe *a, gb_fe *out);

/* SPAKE2+ prover helpers (used by tests / controller tooling). */
bool gb_spake2_prover_round1(const uint8_t w0[32], const uint8_t w1[32],
                             const uint8_t x[32],
                             uint8_t pA_compressed[33],
                             uint8_t pA_uncompressed[65]);
bool gb_spake2_prover_round2(const uint8_t w0[32], const uint8_t w1[32],
                             const uint8_t x[32],
                             const uint8_t pA_uncompressed[65],
                             const uint8_t *pB, size_t pB_len,
                             const uint8_t cB[32],
                             const uint8_t context[32],
                             uint8_t cA[32], uint8_t kae[32]);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_CRYPTO_INTERNAL_H */
