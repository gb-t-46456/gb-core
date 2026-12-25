#include "gb_crypto_internal.h"

#include "gbcore/stack/platform/gb_platform.h"

#include <string.h>

static const char gb_spake2_context_label[] = "<GB IISH PAKE V1>";
static const char gb_spake2_key_derivation_label[] = "<GB IISH PAKE KD v1>";
static const char gb_spake2_confirmation_keys_info[] = "ConfirmationKeys";

static void gb_spake2_transcript_absorb(gb_sha256_ctx *hasher,
                                        const uint8_t *data, size_t len)
{
    uint8_t length_bytes[8];
    uint64_t value = (uint64_t)len;
    size_t i;

    for (i = 0; i < 8; i++) {
        length_bytes[i] = (uint8_t)value;
        value >>= 8;
    }
    gb_sha256_update(hasher, length_bytes, sizeof(length_bytes));
    if (len > 0 && data != NULL) {
        gb_sha256_update(hasher, data, len);
    }
}

static bool gb_spake2_transcript_hash(const uint8_t context[32],
                                      const uint8_t pA_uncompressed[65],
                                      const uint8_t pB_uncompressed[65],
                                      const uint8_t z_point[65],
                                      const uint8_t v_point[65],
                                      const uint8_t w0[32],
                                      uint8_t out[32])
{
    uint8_t m_uncompressed[65];
    uint8_t n_uncompressed[65];
    gb_sha256_ctx hasher;

    if (!gb_p256_encode_uncompressed(&gb_p256_spake_m_point, m_uncompressed)) {
        return false;
    }
    if (!gb_p256_encode_uncompressed(&gb_p256_spake_n_point, n_uncompressed)) {
        return false;
    }

    gb_sha256_init(&hasher);
    gb_spake2_transcript_absorb(&hasher, context, 32);
    gb_spake2_transcript_absorb(&hasher, NULL, 0); /* empty prover identity */
    gb_spake2_transcript_absorb(&hasher, NULL, 0); /* empty verifier identity */
    gb_spake2_transcript_absorb(&hasher, m_uncompressed, sizeof(m_uncompressed));
    gb_spake2_transcript_absorb(&hasher, n_uncompressed, sizeof(n_uncompressed));
    gb_spake2_transcript_absorb(&hasher, pA_uncompressed, 65);
    gb_spake2_transcript_absorb(&hasher, pB_uncompressed, 65);
    gb_spake2_transcript_absorb(&hasher, z_point, 65);
    gb_spake2_transcript_absorb(&hasher, v_point, 65);
    gb_spake2_transcript_absorb(&hasher, w0, 32);
    gb_sha256_final(&hasher, out);
    return true;
}

static bool gb_spake2_jac_to_uncompressed(const gb_p256_jacobian *point,
                                          uint8_t out[65])
{
    gb_p256_point affine;
    if (!gb_p256_jac_to_point(point, &affine)) {
        return false;
    }
    return gb_p256_encode_uncompressed(&affine, out);
}

static bool gb_spake2_random_scalar(uint8_t out[32])
{
    size_t attempt;
    for (attempt = 0; attempt < 128; attempt++) {
        gb_platform_random(out, 32);
        if (gb_p256_scalar_is_valid(out)) {
            return true;
        }
    }
    return false;
}

bool gb_spake2_derive_verifier(const uint8_t *passcode, size_t passcode_len,
                               const uint8_t *salt, size_t salt_len,
                               uint32_t iterations,
                               gb_spake2_verifier *out)
{
    uint8_t derived[80];
    gb_spake2_verifier verifier;

    if (out == NULL || iterations == 0) {
        return false;
    }
    if ((passcode == NULL && passcode_len > 0) ||
        (salt == NULL && salt_len > 0)) {
        return false;
    }

    memset(derived, 0, sizeof(derived));
    gb_pbkdf2_hmac_sha256(passcode, passcode_len, salt, salt_len, iterations,
                          derived, sizeof(derived));
    if (!gb_p256_scalar_reduce(derived, 40, verifier.w0)) {
        return false;
    }
    if (!gb_p256_scalar_reduce(derived + 40, 40, verifier.w1)) {
        return false;
    }
    if (!gb_p256_public_key(verifier.w1, &verifier.l)) {
        return false;
    }
    *out = verifier;
    return true;
}

void gb_spake2_context(const uint8_t *req, size_t req_len,
                       const uint8_t *rsp, size_t rsp_len,
                       uint8_t out[32])
{
    gb_sha256_ctx hasher;

    if (out == NULL) {
        return;
    }
    gb_sha256_init(&hasher);
    gb_sha256_update(&hasher, (const uint8_t *)gb_spake2_context_label,
                     sizeof(gb_spake2_context_label) - 1);
    if (req != NULL && req_len > 0) {
        gb_sha256_update(&hasher, req, req_len);
    }
    if (rsp != NULL && rsp_len > 0) {
        gb_sha256_update(&hasher, rsp, rsp_len);
    }
    gb_sha256_final(&hasher, out);
}

bool gb_spake2_respond(const gb_spake2_verifier *verifier,
                       const uint8_t *pA, size_t pA_len,
                       const uint8_t *y_scalar,
                       const uint8_t context[32],
                       gb_spake2_responder *out)
{
    gb_p256_point point_a, point_affine;
    gb_p256_jacobian a_jac, m_w0_jac, n_w0_jac, yg_jac;
    gb_p256_jacobian y_point_jac, unblinded_jac, z_jac, v_jac;
    gb_spake2_responder responder;
    uint8_t y_bytes[32];
    uint8_t pA_uncompressed[65];
    uint8_t pB_uncompressed[65];
    uint8_t z_point[65];
    uint8_t v_point[65];
    uint8_t kca[16];
    uint8_t kcb[16];

    if (verifier == NULL || pA == NULL || pA_len == 0 ||
        context == NULL || out == NULL) {
        return false;
    }
    if (!gb_p256_is_valid_public_point(&verifier->l)) {
        return false;
    }
    if (!gb_p256_decode_point(pA, pA_len, &point_a) || point_a.infinity) {
        return false;
    }

    if (y_scalar != NULL) {
        if (!gb_p256_scalar_is_valid(y_scalar)) {
            return false;
        }
        memcpy(y_bytes, y_scalar, sizeof(y_bytes));
    } else if (!gb_spake2_random_scalar(y_bytes)) {
        return false;
    }

    if (!gb_p256_encode_uncompressed(&point_a, pA_uncompressed)) {
        return false;
    }

    /* pB = y*G + w0*N */
    if (!gb_p256_public_key(y_bytes, &point_affine)) {
        return false;
    }
    gb_p256_point_to_jac(&point_affine, &yg_jac);
    gb_p256_point_to_jac(&gb_p256_spake_n_point, &a_jac);
    gb_p256_jac_mul_bytes(&a_jac, verifier->w0, &n_w0_jac);
    gb_p256_jac_add(&yg_jac, &n_w0_jac, &y_point_jac);
    if (!gb_spake2_jac_to_uncompressed(&y_point_jac, pB_uncompressed)) {
        return false;
    }

    /* unblindedA = pA - w0*M */
    gb_p256_point_to_jac(&point_a, &a_jac);
    gb_p256_point_to_jac(&gb_p256_spake_m_point, &m_w0_jac);
    gb_p256_jac_mul_bytes(&m_w0_jac, verifier->w0, &m_w0_jac);
    gb_p256_jac_sub(&a_jac, &m_w0_jac, &unblinded_jac);
    if (gb_p256_jac_is_infinity(&unblinded_jac)) {
        return false;
    }

    /* Z = y * unblindedA, V = y * L */
    gb_p256_jac_mul_bytes(&unblinded_jac, y_bytes, &z_jac);
    if (!gb_spake2_jac_to_uncompressed(&z_jac, z_point)) {
        return false;
    }
    gb_p256_point_to_jac(&verifier->l, &v_jac);
    gb_p256_jac_mul_bytes(&v_jac, y_bytes, &v_jac);
    if (!gb_spake2_jac_to_uncompressed(&v_jac, v_point)) {
        return false;
    }

    if (!gb_spake2_transcript_hash(context, pA_uncompressed, pB_uncompressed,
                                   z_point, v_point, verifier->w0,
                                   responder.kae)) {
        return false;
    }
    gb_spake2_confirmation_keys(responder.kae, kca, kcb);
    gb_hmac_sha256(kcb, sizeof(kcb), pA_uncompressed,
                   sizeof(pA_uncompressed), responder.cB);
    memcpy(responder.pA_uncompressed, pA_uncompressed,
           sizeof(responder.pA_uncompressed));
    memcpy(responder.pB_uncompressed, pB_uncompressed,
           sizeof(responder.pB_uncompressed));

    *out = responder;
    return true;
}

bool gb_spake2_verify_prover(const gb_spake2_responder *responder,
                             const uint8_t cA[32])
{
    uint8_t kca[16];
    uint8_t kcb[16];
    uint8_t expected[32];

    if (responder == NULL || cA == NULL) {
        return false;
    }
    gb_spake2_confirmation_keys(responder->kae, kca, kcb);
    gb_hmac_sha256(kca, sizeof(kca), responder->pB_uncompressed,
                   sizeof(responder->pB_uncompressed), expected);
    return gb_ct_equal(expected, cA, sizeof(expected));
}

void gb_spake2_confirmation_keys(const uint8_t kae[32],
                                 uint8_t kca[16], uint8_t kcb[16])
{
    uint8_t material[32];

    if (kae == NULL || kca == NULL || kcb == NULL) {
        return;
    }
    gb_hkdf_sha256(kae, 16, NULL, 0,
                   (const uint8_t *)gb_spake2_confirmation_keys_info,
                   sizeof(gb_spake2_confirmation_keys_info) - 1,
                   material, sizeof(material));
    memcpy(kca, material, 16);
    memcpy(kcb, material + 16, 16);
}

void gb_spake2_key_material(const uint8_t ke[16], uint8_t i2r[16],
                            uint8_t r2i[16], uint8_t attest_challenge[16])
{
    uint8_t material[48];

    if (ke == NULL || i2r == NULL || r2i == NULL || attest_challenge == NULL) {
        return;
    }
    gb_hkdf_sha256(ke, 16, NULL, 0,
                   (const uint8_t *)gb_spake2_key_derivation_label,
                   sizeof(gb_spake2_key_derivation_label) - 1,
                   material, sizeof(material));
    memcpy(i2r, material, 16);
    memcpy(r2i, material + 16, 16);
    memcpy(attest_challenge, material + 32, 16);
}

/* ------------------------------------------------------------------------- */
/* Prover helpers (tests / controller tooling)                                */
/* ------------------------------------------------------------------------- */

bool gb_spake2_prover_round1(const uint8_t w0[32], const uint8_t w1[32],
                             const uint8_t x[32],
                             uint8_t pA_compressed[33],
                             uint8_t pA_uncompressed[65])
{
    gb_p256_jacobian g_jac, m_jac, xg_jac, wm_jac, sum_jac;
    gb_p256_point pA;

    (void)w1;
    if (w0 == NULL || x == NULL || pA_compressed == NULL ||
        pA_uncompressed == NULL) {
        return false;
    }
    gb_p256_point_to_jac(&gb_p256_generator_point, &g_jac);
    gb_p256_jac_mul_bytes(&g_jac, x, &xg_jac);
    gb_p256_point_to_jac(&gb_p256_spake_m_point, &m_jac);
    gb_p256_jac_mul_bytes(&m_jac, w0, &wm_jac);
    gb_p256_jac_add(&xg_jac, &wm_jac, &sum_jac);
    if (!gb_p256_jac_to_point(&sum_jac, &pA)) {
        return false;
    }
    if (!gb_p256_encode_compressed(&pA, pA_compressed)) {
        return false;
    }
    if (!gb_p256_encode_uncompressed(&pA, pA_uncompressed)) {
        return false;
    }
    return true;
}

bool gb_spake2_prover_round2(const uint8_t w0[32], const uint8_t w1[32],
                             const uint8_t x[32],
                             const uint8_t pA_uncompressed[65],
                             const uint8_t *pB, size_t pB_len,
                             const uint8_t cB[32],
                             const uint8_t context[32],
                             uint8_t cA[32], uint8_t kae[32])
{
    gb_p256_point point_b;
    gb_p256_jacobian b_jac, n_w0_jac, unblinded_jac, z_jac, v_jac;
    uint8_t pB_uncompressed[65];
    uint8_t z_point[65];
    uint8_t v_point[65];
    uint8_t kae_value[32];
    uint8_t kca[16];
    uint8_t kcb[16];
    uint8_t expected_cB[32];

    if (w0 == NULL || w1 == NULL || x == NULL || pA_uncompressed == NULL ||
        pB == NULL || pB_len == 0 || cB == NULL || context == NULL ||
        cA == NULL || kae == NULL) {
        return false;
    }
    if (!gb_p256_decode_point(pB, pB_len, &point_b) || point_b.infinity) {
        return false;
    }
    if (!gb_p256_encode_uncompressed(&point_b, pB_uncompressed)) {
        return false;
    }

    gb_p256_point_to_jac(&point_b, &b_jac);
    gb_p256_point_to_jac(&gb_p256_spake_n_point, &n_w0_jac);
    gb_p256_jac_mul_bytes(&n_w0_jac, w0, &n_w0_jac);
    gb_p256_jac_sub(&b_jac, &n_w0_jac, &unblinded_jac);
    if (gb_p256_jac_is_infinity(&unblinded_jac)) {
        return false;
    }

    gb_p256_jac_mul_bytes(&unblinded_jac, x, &z_jac);
    if (!gb_spake2_jac_to_uncompressed(&z_jac, z_point)) {
        return false;
    }
    gb_p256_jac_mul_bytes(&unblinded_jac, w1, &v_jac);
    if (!gb_spake2_jac_to_uncompressed(&v_jac, v_point)) {
        return false;
    }

    if (!gb_spake2_transcript_hash(context, pA_uncompressed, pB_uncompressed,
                                   z_point, v_point, w0, kae_value)) {
        return false;
    }
    gb_spake2_confirmation_keys(kae_value, kca, kcb);
    gb_hmac_sha256(kcb, sizeof(kcb), pA_uncompressed, 65, expected_cB);
    if (!gb_ct_equal(expected_cB, cB, sizeof(expected_cB))) {
        return false;
    }
    gb_hmac_sha256(kca, sizeof(kca), pB_uncompressed, 65, cA);
    memcpy(kae, kae_value, sizeof(kae_value));
    return true;
}
