#include "test_util.h"

#include "gbcore/stack/codec/gb_codec.h"
#include "gbcore/stack/crypto/gb_crypto.h"
#include "gb_crypto_internal.h"

#include <stdlib.h>

static void scalar_from_byte(uint8_t scalar[32], uint8_t value)
{
    memset(scalar, 0, 32);
    scalar[31] = value;
}

static void test_hashes(void)
{
    uint8_t out[64];
    char hex[129];
    const uint8_t *text = (const uint8_t *)"abc";

    gb_sha256(text, 3, out);
    gb_hex_encode(out, 32, hex, false);
    CHECK_STR_EQ(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    gb_sha256((const uint8_t *)"", 0, out);
    gb_hex_encode(out, 32, hex, false);
    CHECK_STR_EQ(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    uint8_t key[20];
    memset(key, 0x0b, sizeof(key));
    gb_hmac_sha256(key, sizeof(key), (const uint8_t *)"Hi There", 8, out);
    gb_hex_encode(out, 32, hex, false);
    CHECK_STR_EQ(hex, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");

    uint8_t ikm[22];
    memset(ikm, 0x0b, sizeof(ikm));
    uint8_t salt[13];
    for (uint8_t i = 0; i < sizeof(salt); i++) salt[i] = i;
    uint8_t info[10];
    for (uint8_t i = 0; i < sizeof(info); i++) info[i] = (uint8_t)(0xf0 + i);
    gb_hkdf_sha256(ikm, sizeof(ikm), salt, sizeof(salt), info, sizeof(info), out, 42);
    gb_hex_encode(out, 42, hex, false);
    CHECK_STR_EQ(hex,
                 "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf"
                 "34007208d5b887185865");

    gb_pbkdf2_hmac_sha256((const uint8_t *)"password", 8, (const uint8_t *)"salt", 4,
                          1, out, 32);
    gb_hex_encode(out, 32, hex, false);
    CHECK_STR_EQ(hex, "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");

    const uint8_t a[4] = { 1, 2, 3, 4 };
    const uint8_t b[4] = { 1, 2, 3, 4 };
    const uint8_t c[4] = { 1, 2, 3, 5 };
    CHECK(gb_ct_equal(a, b, 4));
    CHECK(!gb_ct_equal(a, c, 4));
}

static void test_aes_ccm(void)
{
    const uint8_t key[16] = {
        0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,
        0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf
    };
    const uint8_t nonce[13] = {
        0x00, 0x00, 0x00, 0x03, 0x02, 0x01, 0x00, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5
    };
    const uint8_t aad[8] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 };
    const uint8_t plain[23] = {
        0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
        0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e
    };
    const uint8_t expected[23] = {
        0x58, 0x8c, 0x97, 0x9a, 0x61, 0xc6, 0x63, 0xd2,
        0xf0, 0x66, 0xd0, 0xc2, 0xc0, 0xf9, 0x89, 0x80,
        0x6d, 0x5f, 0x6b, 0x61, 0xda, 0xc3, 0x84
    };
    uint8_t out[32];
    size_t out_len = 0;
    /* RFC 3610 packet vector #1: ciphertext = 588c...ac384, MIC = 17e8d12cfdf926e0. */
    const uint8_t expected_mic[8] = {
        0x17, 0xe8, 0xd1, 0x2c, 0xfd, 0xf9, 0x26, 0xe0
    };
    CHECK(gb_aes_ccm_seal(key, nonce, sizeof(nonce), aad, sizeof(aad),
                          plain, sizeof(plain), 8, out, &out_len));
    CHECK_INT_EQ(out_len, 31);
    CHECK_BYTES_EQ(out, expected, 23);
    CHECK_BYTES_EQ(out + 23, expected_mic, 8);

    uint8_t opened[23];
    size_t opened_len = 0;
    CHECK(gb_aes_ccm_open(key, nonce, sizeof(nonce), aad, sizeof(aad),
                          out, out_len, 8, opened, &opened_len));
    CHECK_INT_EQ(opened_len, 23);
    CHECK_BYTES_EQ(opened, plain, 23);

    out[3] ^= 0x01;
    CHECK(!gb_aes_ccm_open(key, nonce, sizeof(nonce), aad, sizeof(aad),
                           out, out_len, 8, opened, &opened_len));
    CHECK(!gb_aes_ccm_seal(key, nonce, 5, aad, sizeof(aad),
                           plain, sizeof(plain), 8, out, &out_len));
    CHECK(!gb_aes_ccm_seal(key, nonce, sizeof(nonce), aad, sizeof(aad),
                           plain, sizeof(plain), 3, out, &out_len));

    /* NIST AES-128 ECB single block: key 000102...0f, plaintext 001122...ff. */
    uint8_t ecb_key[16], ecb_in[16], ecb_out[16];
    for (uint8_t i = 0; i < 16; i++) {
        ecb_key[i] = i;
        ecb_in[i] = (uint8_t)(i * 0x11);
    }
    gb_aes128_ecb_encrypt_block(ecb_key, ecb_in, ecb_out);
    const uint8_t ecb_expected[16] = {
        0x69, 0xc4, 0xe0, 0xd8, 0x6a, 0x7b, 0x04, 0x30,
        0xd8, 0xcd, 0xb7, 0x80, 0x70, 0xb4, 0xc5, 0x5a
    };
    CHECK_BYTES_EQ(ecb_out, ecb_expected, 16);
}


static bool ecdsa_verify(const gb_p256_point *pub, const uint8_t digest[32],
                         const uint8_t rs[64])
{
    gb_fe r, s, e, s_inv, u1, u2, x_mod_n;
    gb_p256_fe_from_be(rs, &r);
    gb_p256_fe_from_be(rs + 32, &s);
    if (gb_p256_fe_is_zero(&r) || gb_p256_fe_is_zero(&s)) return false;
    gb_p256_fe_from_be(digest, &e);
    gb_p256_order_reduce_once(&e, &e);
    gb_p256_order_inv_fn(&s, &s_inv);
    gb_p256_order_mul_fn(&e, &s_inv, &u1);
    gb_p256_order_mul_fn(&r, &s_inv, &u2);
    uint8_t u1_bytes[32], u2_bytes[32];
    gb_p256_fe_to_be(&u1, u1_bytes);
    gb_p256_fe_to_be(&u2, u2_bytes);

    gb_p256_jacobian base, pub_j, p1, p2, sum;
    gb_p256_point_to_jac(&gb_p256_generator_point, &base);
    gb_p256_point_to_jac(pub, &pub_j);
    gb_p256_jac_mul_bytes(&base, u1_bytes, &p1);
    gb_p256_jac_mul_bytes(&pub_j, u2_bytes, &p2);
    gb_p256_jac_add(&p1, &p2, &sum);
    gb_p256_point result;
    if (!gb_p256_jac_to_point(&sum, &result)) return false;
    gb_p256_fe_from_be(result.x, &x_mod_n);
    gb_p256_order_reduce_once(&x_mod_n, &x_mod_n);
    return gb_p256_fe_equal(&x_mod_n, &r);
}

static void test_p256(void)
{
    const uint8_t gx[32] = {
        0x6b, 0x17, 0xd1, 0xf2, 0xe1, 0x2c, 0x42, 0x47,
        0xf8, 0xbc, 0xe6, 0xe5, 0x63, 0xa4, 0x40, 0xf2,
        0x77, 0x03, 0x7d, 0x81, 0x2d, 0xeb, 0x33, 0xa0,
        0xf4, 0xa1, 0x39, 0x45, 0xd8, 0x98, 0xc2, 0x96
    };
    const uint8_t gy[32] = {
        0x4f, 0xe3, 0x42, 0xe2, 0xfe, 0x1a, 0x7f, 0x9b,
        0x8e, 0xe7, 0xeb, 0x4a, 0x7c, 0x0f, 0x9e, 0x16,
        0x2b, 0xce, 0x33, 0x57, 0x6b, 0x31, 0x5e, 0xce,
        0xcb, 0xb6, 0x40, 0x68, 0x37, 0xbf, 0x51, 0xf5
    };
    uint8_t g[32];
    memset(g, 0, 32);
    g[31] = 1;
    CHECK(gb_p256_scalar_is_valid(g));
    gb_p256_point one;
    CHECK(gb_p256_public_key(g, &one));
    CHECK(gb_p256_is_valid_public_point(&one));
    CHECK_BYTES_EQ(one.x, gx, 32);
    CHECK_BYTES_EQ(one.y, gy, 32);

    uint8_t two[32];
    memset(two, 0, 32);
    two[31] = 2;
    gb_p256_point two_g;
    CHECK(gb_p256_public_key(two, &two_g));
    const uint8_t two_gx[32] = {
        0x7c, 0xf2, 0x7b, 0x18, 0x8d, 0x03, 0x4f, 0x7e,
        0x8a, 0x52, 0x38, 0x03, 0x04, 0xb5, 0x1a, 0xc3,
        0xc0, 0x89, 0x69, 0xe2, 0x77, 0xf2, 0x1b, 0x35,
        0xa6, 0x0b, 0x48, 0xfc, 0x47, 0x66, 0x99, 0x78
    };
    const uint8_t two_gy[32] = {
        0x07, 0x77, 0x55, 0x10, 0xdb, 0x8e, 0xd0, 0x40,
        0x29, 0x3d, 0x9a, 0xc6, 0x9f, 0x74, 0x30, 0xdb,
        0xba, 0x7d, 0xad, 0xe6, 0x3c, 0xe9, 0x82, 0x29,
        0x9e, 0x04, 0xb7, 0x9d, 0x22, 0x78, 0x73, 0xd1
    };
    CHECK_BYTES_EQ(two_g.x, two_gx, 32);
    CHECK_BYTES_EQ(two_g.y, two_gy, 32);

    uint8_t zero[32];
    memset(zero, 0, 32);
    CHECK(!gb_p256_scalar_is_valid(zero));
    const uint8_t order[32] = {
        0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xbc, 0xe6, 0xfa, 0xad, 0xa7, 0x17, 0x9e, 0x84,
        0xf3, 0xb9, 0xca, 0xc2, 0xfc, 0x63, 0x25, 0x51
    };
    CHECK(!gb_p256_scalar_is_valid(order));
    uint8_t order_minus_one[32];
    memcpy(order_minus_one, order, 32);
    order_minus_one[31]--;
    CHECK(gb_p256_scalar_is_valid(order_minus_one));
    uint8_t reduced[32];
    CHECK(gb_p256_scalar_reduce(order, 32, reduced));
    CHECK_INT_EQ(reduced[31], 0);
    CHECK(gb_p256_scalar_reduce(order_minus_one, 32, reduced));
    CHECK_BYTES_EQ(reduced, order_minus_one, 32);

    uint8_t comp[33], uncomp[65], comp2[33];
    CHECK(gb_p256_encode_compressed(&one, comp));
    CHECK_INT_EQ(comp[0], 0x02 | (gy[31] & 1));
    CHECK(gb_p256_encode_uncompressed(&one, uncomp));
    CHECK_INT_EQ(uncomp[0], 0x04);
    CHECK_BYTES_EQ(uncomp + 1, gx, 32);
    CHECK_BYTES_EQ(uncomp + 33, gy, 32);
    gb_p256_point decoded;
    CHECK(gb_p256_decode_point(comp, sizeof(comp), &decoded));
    CHECK_BYTES_EQ(decoded.x, gx, 32);
    CHECK_BYTES_EQ(decoded.y, gy, 32);
    CHECK(gb_p256_decode_point(uncomp, sizeof(uncomp), &decoded));
    CHECK(gb_p256_encode_compressed(&decoded, comp2));
    CHECK_BYTES_EQ(comp2, comp, 33);
    CHECK(!gb_p256_decode_point(comp, 32, &decoded));
    comp[0] = 0x04;
    CHECK(!gb_p256_decode_point(comp, sizeof(comp), &decoded));

    uint8_t a[32], b[32];
    scalar_from_byte(a, 7);
    scalar_from_byte(b, 11);
    gb_p256_point pub_a, pub_b;
    CHECK(gb_p256_public_key(a, &pub_a));
    CHECK(gb_p256_public_key(b, &pub_b));
    uint8_t shared_a[32], shared_b[32];
    CHECK(gb_p256_ecdh(a, &pub_b, shared_a));
    CHECK(gb_p256_ecdh(b, &pub_a, shared_b));
    CHECK_BYTES_EQ(shared_a, shared_b, 32);
    CHECK(!gb_p256_ecdh(zero, &pub_a, shared_a));

    uint8_t digest[32];
    gb_sha256((const uint8_t *)"sign me", 7, digest);
    uint8_t k[32], sig1[64], sig2[64], sig3[64];
    scalar_from_byte(k, 0x42);
    CHECK(gb_p256_ecdsa_sign(a, digest, k, sig1));
    CHECK(gb_p256_ecdsa_sign(a, digest, k, sig2));
    CHECK_BYTES_EQ(sig1, sig2, 64);
    digest[0] ^= 0x01;
    CHECK(gb_p256_ecdsa_sign(a, digest, k, sig3));
    CHECK(memcmp(sig1, sig3, 64) != 0);
    /* Verify using the public key derived from scalar a. */
    uint8_t d0[32];
    gb_sha256((const uint8_t *)"sign me", 7, d0);
    CHECK(ecdsa_verify(&pub_a, d0, sig1));
    CHECK(!ecdsa_verify(&pub_a, digest, sig1));
    CHECK(!ecdsa_verify(&pub_b, d0, sig1));
    /* r and s must be non-zero. */
    uint8_t any_r = 0, any_s = 0;
    for (int i = 0; i < 32; i++) { any_r |= sig1[i]; any_s |= sig1[32 + i]; }
    CHECK(any_r != 0 && any_s != 0);
}

static void test_spake2(void)
{
    const char *passcode = "13579246807";
    uint8_t salt[16];
    for (uint8_t i = 0; i < sizeof(salt); i++) salt[i] = (uint8_t)(0x10 + i);
    gb_spake2_verifier verifier;
    CHECK(gb_spake2_derive_verifier((const uint8_t *)passcode, strlen(passcode),
                                    salt, sizeof(salt), 1000, &verifier));
    CHECK(verifier.w0[0] != 0 || verifier.w0[31] != 0);
    CHECK(gb_p256_is_valid_public_point(&verifier.l));

    const uint8_t req[] = { 0x11, 0x22, 0x33, 0x44 };
    const uint8_t rsp[] = { 0x12, 0xaa, 0xbb, 0xcc, 0xdd };
    uint8_t context[32];
    gb_spake2_context(req, sizeof(req), rsp, sizeof(rsp), context);

    uint8_t x[32], y[32];
    scalar_from_byte(x, 7);
    scalar_from_byte(y, 9);
    uint8_t pA_comp[33], pA_uncomp[65];
    CHECK(gb_spake2_prover_round1(verifier.w0, verifier.w1, x, pA_comp, pA_uncomp));

    gb_spake2_responder responder;
    CHECK(gb_spake2_respond(&verifier, pA_comp, sizeof(pA_comp), y, context, &responder));
    CHECK(responder.kae[0] != 0 || responder.kae[31] != 0);

    uint8_t cA[32], kae_prover[32];
    CHECK(gb_spake2_prover_round2(verifier.w0, verifier.w1, x, pA_uncomp,
                                  responder.pB_uncompressed, sizeof(responder.pB_uncompressed),
                                  responder.cB, context, cA, kae_prover));
    CHECK(gb_spake2_verify_prover(&responder, cA));
    CHECK_BYTES_EQ(kae_prover, responder.kae, 32);

    cA[0] ^= 0xFF;
    CHECK(!gb_spake2_verify_prover(&responder, cA));

    /* A wrong passcode must not produce a matching confirmation. */
    gb_spake2_verifier wrong;
    CHECK(gb_spake2_derive_verifier((const uint8_t *)"00000000000", 11,
                                    salt, sizeof(salt), 1000, &wrong));
    uint8_t wrong_cA[32], wrong_kae[32];
    bool ok = gb_spake2_prover_round2(wrong.w0, wrong.w1, x, pA_uncomp,
                                      responder.pB_uncompressed,
                                      sizeof(responder.pB_uncompressed),
                                      responder.cB, context, wrong_cA, wrong_kae);
    CHECK(!ok || memcmp(wrong_cA, cA, 32) != 0);
    if (ok) CHECK(!gb_spake2_verify_prover(&responder, wrong_cA));

    uint8_t kca[16], kcb[16], i2r[16], r2i[16], challenge[16];
    gb_spake2_confirmation_keys(responder.kae, kca, kcb);
    CHECK(memcmp(kca, kcb, 16) != 0);
    gb_spake2_key_material(responder.kae + 16, i2r, r2i, challenge);
    uint8_t i2r2[16], r2i2[16], challenge2[16];
    gb_spake2_key_material(responder.kae + 16, i2r2, r2i2, challenge2);
    CHECK_BYTES_EQ(i2r, i2r2, 16);
    CHECK_BYTES_EQ(r2i, r2i2, 16);
    CHECK_BYTES_EQ(challenge, challenge2, 16);
    CHECK(memcmp(i2r, r2i, 16) != 0);
    uint8_t any_chal = 0;
    for (int i = 0; i < 16; i++) any_chal |= challenge[i];
    CHECK(any_chal != 0);

    CHECK(!gb_spake2_derive_verifier((const uint8_t *)passcode, strlen(passcode),
                                     salt, sizeof(salt), 0, &verifier));
}

static void test_credentials(void)
{
#ifdef GB_TEST_CREDENTIALS_JSON
    FILE *f = fopen(GB_TEST_CREDENTIALS_JSON, "rb");
    if (f) {
        CHECK(fseek(f, 0, SEEK_END) == 0);
        long size = ftell(f);
        CHECK(size > 0);
        CHECK(fseek(f, 0, SEEK_SET) == 0);
        char *json = (char *)malloc((size_t)size + 1);
        CHECK(json != NULL);
        if (json) {
            size_t n = fread(json, 1, (size_t)size, f);
            json[n] = '\0';
            gb_credentials creds;
            memset(&creds, 0, sizeof(creds));
            CHECK(gb_credentials_from_json_text(json, &creds));
            CHECK(creds.cert_chain_len > 0);
            CHECK(creds.cert_chain_der != NULL);
            if (creds.cert_chain_der && creds.cert_chain_len > 0) {
                CHECK_INT_EQ(creds.cert_chain_der[0], 0x01);
            }
            CHECK(gb_p256_scalar_is_valid(creds.private_scalar));
            CHECK(creds.device_cert_pem != NULL);
            CHECK(creds.root_cert_pem != NULL);

            const uint8_t nonce[16] = {
                1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16
            };
            const uint8_t challenge[16] = {
                16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1
            };
            uint8_t sig1[64], sig2[64], sig3[64];
            CHECK(gb_credentials_sign_attestation(&creds, nonce, sizeof(nonce),
                                                  challenge, sig1));
            CHECK(gb_credentials_sign_attestation(&creds, nonce, sizeof(nonce),
                                                  challenge, sig2));
            const uint8_t nonce2[16] = {
                1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 17
            };
            CHECK(gb_credentials_sign_attestation(&creds, nonce2, sizeof(nonce2),
                                                  challenge, sig3));
            gb_p256_point cred_pub;
            CHECK(gb_p256_public_key(creds.private_scalar, &cred_pub));
            uint8_t digest1[32], digest3[32];
            uint8_t hash_input[32];
            memcpy(hash_input, nonce, 16);
            memcpy(hash_input + 16, challenge, 16);
            gb_sha256(hash_input, sizeof(hash_input), digest1);
            memcpy(hash_input, nonce2, 16);
            gb_sha256(hash_input, sizeof(hash_input), digest3);
            CHECK(ecdsa_verify(&cred_pub, digest1, sig1));
            CHECK(ecdsa_verify(&cred_pub, digest1, sig2));
            CHECK(ecdsa_verify(&cred_pub, digest3, sig3));
            CHECK(!ecdsa_verify(&cred_pub, digest1, sig3));
            gb_credentials_free(&creds);
            free(json);
        }
        fclose(f);
    } else {
        fprintf(stderr, "  note: credentials JSON not found, skipping\n");
    }
#else
    fprintf(stderr, "  note: GB_TEST_CREDENTIALS_JSON not defined, skipping\n");
#endif

    gb_credentials bad;
    memset(&bad, 0, sizeof(bad));
    CHECK(!gb_credentials_from_json_text("{}", &bad));
    CHECK(!gb_credentials_from_json_text("not json", &bad));
}

int main(void)
{
    TEST_RUN(test_hashes);
    TEST_RUN(test_aes_ccm);
    TEST_RUN(test_p256);
    TEST_RUN(test_spake2);
    TEST_RUN(test_credentials);
    return test_summary("test_crypto");
}
