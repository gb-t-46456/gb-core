#ifndef GBCORE_GB_CRYPTO_H
#define GBCORE_GB_CRYPTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GB_SHA256_SIZE 32
#define GB_P256_SCALAR_SIZE 32
#define GB_P256_POINT_COMPRESSED_SIZE 33
#define GB_P256_POINT_UNCOMPRESSED_SIZE 65

void gb_sha256(const uint8_t *data, size_t len, uint8_t out[GB_SHA256_SIZE]);
void gb_hmac_sha256(const uint8_t *key, size_t key_len,
                    const uint8_t *msg, size_t msg_len,
                    uint8_t out[GB_SHA256_SIZE]);
void gb_hkdf_sha256(const uint8_t *ikm, size_t ikm_len,
                    const uint8_t *salt, size_t salt_len,
                    const uint8_t *info, size_t info_len,
                    uint8_t *out, size_t out_len);
void gb_pbkdf2_hmac_sha256(const uint8_t *password, size_t password_len,
                           const uint8_t *salt, size_t salt_len,
                           uint32_t iterations,
                           uint8_t *out, size_t out_len);
bool gb_ct_equal(const uint8_t *a, const uint8_t *b, size_t len);

/* AES-128-CCM (RFC 3610). nonce_len 7..13, mic_len even 4..16. */
bool gb_aes_ccm_seal(const uint8_t key[16],
                     const uint8_t *nonce, size_t nonce_len,
                     const uint8_t *aad, size_t aad_len,
                     const uint8_t *plain, size_t plain_len,
                     uint8_t mic_len,
                     uint8_t *out, size_t *out_len);
bool gb_aes_ccm_open(const uint8_t key[16],
                     const uint8_t *nonce, size_t nonce_len,
                     const uint8_t *aad, size_t aad_len,
                     const uint8_t *data, size_t data_len,
                     uint8_t mic_len,
                     uint8_t *out, size_t *out_len);
void gb_aes128_ecb_encrypt_block(const uint8_t key[16],
                                 const uint8_t in[16], uint8_t out[16]);

typedef struct gb_p256_point {
    uint8_t x[32];
    uint8_t y[32];
    bool infinity;
} gb_p256_point;

bool gb_p256_public_key(const uint8_t scalar[32], gb_p256_point *out);
bool gb_p256_decode_point(const uint8_t *encoded, size_t len, gb_p256_point *out);
bool gb_p256_encode_compressed(const gb_p256_point *point, uint8_t out[33]);
bool gb_p256_encode_uncompressed(const gb_p256_point *point, uint8_t out[65]);
bool gb_p256_is_valid_public_point(const gb_p256_point *point);
bool gb_p256_ecdh(const uint8_t scalar[32], const gb_p256_point *peer,
                  uint8_t secret_x[32]);
bool gb_p256_scalar_is_valid(const uint8_t scalar[32]);
bool gb_p256_scalar_reduce(const uint8_t *bytes, size_t len, uint8_t out[32]);
/* Deterministic when `k` is non-NULL (used by tests), random otherwise. */
bool gb_p256_ecdsa_sign(const uint8_t priv[32], const uint8_t digest[32],
                        const uint8_t *k, uint8_t rs[64]);

/* SPAKE2+ P-256 (GB/T 46456 Part 1 8.5.3.3.1). */
typedef struct gb_spake2_verifier {
    uint8_t w0[32];
    uint8_t w1[32];
    gb_p256_point l;
} gb_spake2_verifier;

typedef struct gb_spake2_responder {
    uint8_t pA_uncompressed[65];
    uint8_t pB_uncompressed[65];
    uint8_t kae[32];
    uint8_t cB[32];
} gb_spake2_responder;

bool gb_spake2_derive_verifier(const uint8_t *passcode, size_t passcode_len,
                               const uint8_t *salt, size_t salt_len,
                               uint32_t iterations,
                               gb_spake2_verifier *out);
/* Context = SHA256("<GB IISH PAKE V1>" || req_payload || rsp_payload). */
void gb_spake2_context(const uint8_t *req, size_t req_len,
                       const uint8_t *rsp, size_t rsp_len,
                       uint8_t out[32]);
bool gb_spake2_respond(const gb_spake2_verifier *verifier,
                       const uint8_t *pA, size_t pA_len,
                       const uint8_t *y_scalar /* NULL => random */,
                       const uint8_t context[32],
                       gb_spake2_responder *out);
bool gb_spake2_verify_prover(const gb_spake2_responder *responder,
                             const uint8_t cA[32]);
void gb_spake2_confirmation_keys(const uint8_t kae[32], uint8_t kca[16], uint8_t kcb[16]);
void gb_spake2_key_material(const uint8_t ke[16], uint8_t i2r[16],
                            uint8_t r2i[16], uint8_t attest_challenge[16]);

/* Credentials / attestation */
typedef struct gb_credentials {
    uint8_t *cert_chain_der;
    size_t cert_chain_len;
    uint8_t private_scalar[32];
    char *device_cert_pem;
    char *intermediate_cert_pem;
    char *root_cert_pem;
    char *device_key_pem;
} gb_credentials;

bool gb_credentials_from_pem_memory(const char *cert_pem, const char *inter_pem,
                                    const char *root_pem, const char *key_pem,
                                    gb_credentials *out);
bool gb_credentials_from_json_text(const char *json, gb_credentials *out);
void gb_credentials_free(gb_credentials *credentials);
bool gb_credentials_sign_attestation(const gb_credentials *credentials,
                                     const uint8_t *nonce, size_t nonce_len,
                                     const uint8_t challenge[16],
                                     uint8_t signature[64]);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_CRYPTO_H */
