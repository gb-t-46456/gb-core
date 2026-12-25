#include "gb_crypto_internal.h"

#include <tinycore/json_object.h>
#include <tinycore/tiny_alloc.h>

#include <string.h>

/* ------------------------------------------------------------------------- */
/* Base64 / PEM helpers                                                       */
/* ------------------------------------------------------------------------- */

static int gb_b64_value(char c)
{
    if (c >= 'A' && c <= 'Z') {
        return (int)(c - 'A');
    }
    if (c >= 'a' && c <= 'z') {
        return (int)(c - 'a') + 26;
    }
    if (c >= '0' && c <= '9') {
        return (int)(c - '0') + 52;
    }
    if (c == '+') {
        return 62;
    }
    if (c == '/') {
        return 63;
    }
    return -1;
}

static int gb_hex_value(char c)
{
    if (c >= '0' && c <= '9') {
        return (int)(c - '0');
    }
    if (c >= 'a' && c <= 'f') {
        return (int)(c - 'a') + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return (int)(c - 'A') + 10;
    }
    return -1;
}

/* Returns the line body between leading/trailing spaces and tabs. */
static void gb_pem_trim_line(const char *line_start, size_t line_len,
                             size_t *trim_start, size_t *trim_end)
{
    size_t start = 0;
    size_t end = line_len;

    while (start < end && (line_start[start] == ' ' ||
                           line_start[start] == '\t')) {
        start++;
    }
    while (end > start && (line_start[end - 1] == ' ' ||
                           line_start[end - 1] == '\t')) {
        end--;
    }
    *trim_start = start;
    *trim_end = end;
}

static bool gb_pem_count_payload(const char *pem, size_t *count_out)
{
    const char *p = pem;
    size_t total = 0;

    while (*p != '\0') {
        const char *line_start = p;
        size_t line_len, start, end, i;
        bool is_header;

        while (*p != '\0' && *p != '\n' && *p != '\r') {
            p++;
        }
        line_len = (size_t)(p - line_start);
        gb_pem_trim_line(line_start, line_len, &start, &end);
        is_header = (end - start >= 5) &&
                    memcmp(line_start + start, "-----", 5) == 0;
        if (!is_header) {
            for (i = start; i < end; i++) {
                char c = line_start[i];
                if (c == ' ' || c == '\t') {
                    continue;
                }
                if (c != '=' && gb_b64_value(c) < 0) {
                    return false;
                }
                total++;
            }
        }
        while (*p == '\n' || *p == '\r') {
            p++;
        }
    }
    *count_out = total;
    return true;
}

static bool gb_pem_decode_base64(const char *pem, uint8_t **out,
                                 size_t *out_len)
{
    size_t payload_chars = 0;
    size_t quads, quad_index = 0;
    uint8_t *buffer;
    size_t buffer_cap;
    size_t decoded_len = 0;
    char quad[4];
    size_t quad_fill = 0;
    const char *p;

    *out = NULL;
    *out_len = 0;
    if (pem == NULL || !gb_pem_count_payload(pem, &payload_chars)) {
        return false;
    }
    if (payload_chars == 0 || payload_chars % 4 != 0) {
        return false;
    }
    quads = payload_chars / 4;
    buffer_cap = quads * 3;
    buffer = (uint8_t *)tiny_malloc(buffer_cap);
    if (buffer == NULL) {
        return false;
    }

    p = pem;
    while (*p != '\0') {
        const char *line_start = p;
        size_t line_len, start, end, i;
        bool is_header;

        while (*p != '\0' && *p != '\n' && *p != '\r') {
            p++;
        }
        line_len = (size_t)(p - line_start);
        gb_pem_trim_line(line_start, line_len, &start, &end);
        is_header = (end - start >= 5) &&
                    memcmp(line_start + start, "-----", 5) == 0;
        if (!is_header) {
            for (i = start; i < end; i++) {
                char c = line_start[i];
                int v0, v1, v2, v3;
                if (c == ' ' || c == '\t') {
                    continue;
                }
                quad[quad_fill++] = c;
                if (quad_fill < 4) {
                    continue;
                }
                quad_fill = 0;
                v0 = gb_b64_value(quad[0]);
                v1 = gb_b64_value(quad[1]);
                if (v0 < 0 || v1 < 0) {
                    tiny_free(buffer);
                    return false;
                }
                if (quad[2] == '=') {
                    if (quad[3] != '=' || quad_index + 1 != quads) {
                        tiny_free(buffer);
                        return false;
                    }
                    buffer[decoded_len++] =
                        (uint8_t)(((unsigned int)v0 << 2) |
                                  ((unsigned int)v1 >> 4));
                } else {
                    v2 = gb_b64_value(quad[2]);
                    if (v2 < 0) {
                        tiny_free(buffer);
                        return false;
                    }
                    if (quad[3] == '=') {
                        if (quad_index + 1 != quads) {
                            tiny_free(buffer);
                            return false;
                        }
                        buffer[decoded_len++] =
                            (uint8_t)(((unsigned int)v0 << 2) |
                                      ((unsigned int)v1 >> 4));
                        buffer[decoded_len++] =
                            (uint8_t)((((unsigned int)v1 & 0x0FU) << 4) |
                                      ((unsigned int)v2 >> 2));
                    } else {
                        v3 = gb_b64_value(quad[3]);
                        if (v3 < 0) {
                            tiny_free(buffer);
                            return false;
                        }
                        buffer[decoded_len++] =
                            (uint8_t)(((unsigned int)v0 << 2) |
                                      ((unsigned int)v1 >> 4));
                        buffer[decoded_len++] =
                            (uint8_t)((((unsigned int)v1 & 0x0FU) << 4) |
                                      ((unsigned int)v2 >> 2));
                        buffer[decoded_len++] =
                            (uint8_t)((((unsigned int)v2 & 0x03U) << 6) |
                                      (unsigned int)v3);
                    }
                }
                quad_index++;
            }
        }
        while (*p == '\n' || *p == '\r') {
            p++;
        }
    }

    if (quad_fill != 0 || quad_index != quads) {
        tiny_free(buffer);
        return false;
    }
    *out = buffer;
    *out_len = decoded_len;
    return true;
}

/* ------------------------------------------------------------------------- */
/* DER parsing                                                                */
/* ------------------------------------------------------------------------- */

typedef struct gb_der_reader {
    const uint8_t *bytes;
    size_t len;
    size_t offset;
} gb_der_reader;

static bool gb_der_read_tlv(gb_der_reader *reader, uint8_t *tag,
                            const uint8_t **value, size_t *value_len)
{
    size_t offset = reader->offset;
    uint8_t first;
    size_t length;

    if (offset >= reader->len) {
        return false;
    }
    *tag = reader->bytes[offset++];
    if (offset >= reader->len) {
        return false;
    }
    first = reader->bytes[offset++];
    if ((first & 0x80U) == 0) {
        length = (size_t)first;
    } else {
        size_t count = (size_t)(first & 0x7FU);
        size_t i;
        if (count == 0 || count > 4 || count > reader->len - offset) {
            return false;
        }
        length = 0;
        for (i = 0; i < count; i++) {
            length = (length << 8) | (size_t)reader->bytes[offset++];
        }
    }
    if (length > reader->len - offset) {
        return false;
    }
    *value = reader->bytes + offset;
    *value_len = length;
    reader->offset = offset + length;
    return true;
}

static bool gb_extract_private_scalar(const char *key_pem, uint8_t out[32])
{
    uint8_t *der = NULL;
    size_t der_len = 0;
    bool ok = false;

    if (!gb_pem_decode_base64(key_pem, &der, &der_len)) {
        return false;
    }
    {
        gb_der_reader outer = { der, der_len, 0 };
        uint8_t tag_outer;
        const uint8_t *val_outer;
        size_t len_outer;
        if (gb_der_read_tlv(&outer, &tag_outer, &val_outer, &len_outer) &&
            tag_outer == 0x30U) {
            gb_der_reader inner = { val_outer, len_outer, 0 };
            uint8_t tag_first;
            const uint8_t *val_first;
            size_t len_first;
            if (gb_der_read_tlv(&inner, &tag_first, &val_first, &len_first) &&
                tag_first == 0x02U) {
                if (len_first == 1 && val_first[0] == 0) {
                    /* PKCS#8: version, AlgorithmIdentifier, OCTET STRING. */
                    uint8_t tag_alg, tag_octet;
                    const uint8_t *val_alg, *val_octet;
                    size_t len_alg, len_octet;
                    if (gb_der_read_tlv(&inner, &tag_alg, &val_alg, &len_alg) &&
                        gb_der_read_tlv(&inner, &tag_octet, &val_octet,
                                        &len_octet) &&
                        tag_octet == 0x04U) {
                        gb_der_reader nested = { val_octet, len_octet, 0 };
                        uint8_t tag_nested;
                        const uint8_t *val_nested;
                        size_t len_nested;
                        if (gb_der_read_tlv(&nested, &tag_nested, &val_nested,
                                            &len_nested) &&
                            tag_nested == 0x30U) {
                            gb_der_reader sec1 = { val_nested, len_nested, 0 };
                            uint8_t tag_ver, tag_key;
                            const uint8_t *val_ver, *val_key;
                            size_t len_ver, len_key;
                            if (gb_der_read_tlv(&sec1, &tag_ver, &val_ver,
                                                &len_ver) &&
                                tag_ver == 0x02U &&
                                gb_der_read_tlv(&sec1, &tag_key, &val_key,
                                                &len_key) &&
                                tag_key == 0x04U && len_key == 32) {
                                memcpy(out, val_key, 32);
                                ok = true;
                            }
                        }
                    }
                } else {
                    /* SEC1 ECPrivateKey: version, privateKey OCTET STRING. */
                    uint8_t tag_key;
                    const uint8_t *val_key;
                    size_t len_key;
                    if (gb_der_read_tlv(&inner, &tag_key, &val_key,
                                        &len_key) &&
                        tag_key == 0x04U && len_key == 32) {
                        memcpy(out, val_key, 32);
                        ok = true;
                    }
                }
            }
        }
    }
    tiny_free(der);
    return ok;
}

/* ------------------------------------------------------------------------- */
/* Credentials                                                                */
/* ------------------------------------------------------------------------- */

static void gb_credentials_clear(gb_credentials *credentials)
{
    if (credentials == NULL) {
        return;
    }
    tiny_free(credentials->cert_chain_der);
    tiny_free(credentials->device_cert_pem);
    tiny_free(credentials->intermediate_cert_pem);
    tiny_free(credentials->root_cert_pem);
    tiny_free(credentials->device_key_pem);
    memset(credentials, 0, sizeof(*credentials));
}

static bool gb_hex_decode(const char *hex, uint8_t **out, size_t *out_len)
{
    size_t len;
    size_t byte_count;
    size_t i;
    uint8_t *buffer;

    *out = NULL;
    *out_len = 0;
    if (hex == NULL) {
        return false;
    }
    len = strlen(hex);
    if (len % 2 != 0) {
        return false;
    }
    byte_count = len / 2;
    if (byte_count == 0) {
        return true;
    }
    buffer = (uint8_t *)tiny_malloc(byte_count);
    if (buffer == NULL) {
        return false;
    }
    for (i = 0; i < byte_count; i++) {
        int hi = gb_hex_value(hex[i * 2]);
        int lo = gb_hex_value(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            tiny_free(buffer);
            return false;
        }
        buffer[i] = (uint8_t)(((unsigned int)hi << 4) | (unsigned int)lo);
    }
    *out = buffer;
    *out_len = byte_count;
    return true;
}

bool gb_credentials_from_pem_memory(const char *cert_pem, const char *inter_pem,
                                    const char *root_pem, const char *key_pem,
                                    gb_credentials *out)
{
    gb_credentials result;
    uint8_t *cert_der = NULL;
    uint8_t *inter_der = NULL;
    size_t cert_len = 0;
    size_t inter_len = 0;
    uint8_t *chain = NULL;
    size_t chain_len;
    size_t offset;

    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    if (cert_pem == NULL || inter_pem == NULL || root_pem == NULL ||
        key_pem == NULL) {
        return false;
    }
    memset(&result, 0, sizeof(result));

    if (!gb_pem_decode_base64(cert_pem, &cert_der, &cert_len) ||
        !gb_pem_decode_base64(inter_pem, &inter_der, &inter_len)) {
        goto fail;
    }
    if (cert_len > 0xFFFFU || inter_len > 0xFFFFU) {
        goto fail;
    }
    if (!gb_extract_private_scalar(key_pem, result.private_scalar)) {
        goto fail;
    }

    chain_len = 2 + cert_len + 2 + inter_len;
    chain = (uint8_t *)tiny_malloc(chain_len);
    if (chain == NULL) {
        goto fail;
    }
    chain[0] = (uint8_t)(cert_len >> 8);
    chain[1] = (uint8_t)cert_len;
    memcpy(chain + 2, cert_der, cert_len);
    offset = 2 + cert_len;
    chain[offset] = (uint8_t)(inter_len >> 8);
    chain[offset + 1] = (uint8_t)inter_len;
    memcpy(chain + offset + 2, inter_der, inter_len);

    result.cert_chain_der = chain;
    result.cert_chain_len = chain_len;
    result.device_cert_pem = tiny_strdup(cert_pem);
    result.intermediate_cert_pem = tiny_strdup(inter_pem);
    result.root_cert_pem = tiny_strdup(root_pem);
    result.device_key_pem = tiny_strdup(key_pem);
    if (result.device_cert_pem == NULL ||
        result.intermediate_cert_pem == NULL ||
        result.root_cert_pem == NULL ||
        result.device_key_pem == NULL) {
        goto fail;
    }

    tiny_free(cert_der);
    tiny_free(inter_der);
    *out = result;
    return true;

fail:
    tiny_free(cert_der);
    tiny_free(inter_der);
    gb_credentials_clear(&result);
    return false;
}

bool gb_credentials_from_json_text(const char *json, gb_credentials *out)
{
    JsonObject *object = NULL;
    gb_credentials result;
    const char *chain_hex;
    const char *device_pem;
    const char *inter_pem;
    const char *root_pem;
    const char *key_pem;
    bool ok = false;

    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    if (json == NULL) {
        return false;
    }
    memset(&result, 0, sizeof(result));

    object = JsonObject_NewString(json);
    if (object == NULL) {
        return false;
    }
    chain_hex = JsonObject_GetStringValue(object, "certChainDERHex");
    device_pem = JsonObject_GetStringValue(object, "deviceCertificatePEM");
    inter_pem = JsonObject_GetStringValue(object, "intermediateCertificatePEM");
    root_pem = JsonObject_GetStringValue(object, "rootCertificatePEM");
    key_pem = JsonObject_GetStringValue(object, "devicePrivateKeyPEM");
    if (chain_hex == NULL || device_pem == NULL || inter_pem == NULL ||
        root_pem == NULL || key_pem == NULL) {
        goto done;
    }
    if (!gb_hex_decode(chain_hex, &result.cert_chain_der,
                       &result.cert_chain_len)) {
        goto done;
    }
    if (!gb_extract_private_scalar(key_pem, result.private_scalar)) {
        goto done;
    }
    result.device_cert_pem = tiny_strdup(device_pem);
    result.intermediate_cert_pem = tiny_strdup(inter_pem);
    result.root_cert_pem = tiny_strdup(root_pem);
    result.device_key_pem = tiny_strdup(key_pem);
    if (result.device_cert_pem == NULL ||
        result.intermediate_cert_pem == NULL ||
        result.root_cert_pem == NULL ||
        result.device_key_pem == NULL) {
        goto done;
    }

    *out = result;
    ok = true;

done:
    if (!ok) {
        gb_credentials_clear(&result);
    }
    JsonObject_Delete(object);
    return ok;
}

void gb_credentials_free(gb_credentials *credentials)
{
    gb_credentials_clear(credentials);
}

bool gb_credentials_sign_attestation(const gb_credentials *credentials,
                                     const uint8_t *nonce, size_t nonce_len,
                                     const uint8_t challenge[16],
                                     uint8_t signature[64])
{
    gb_sha256_ctx hasher;
    uint8_t digest[GB_SHA256_SIZE];

    if (credentials == NULL || challenge == NULL || signature == NULL) {
        return false;
    }
    if (nonce == NULL && nonce_len > 0) {
        return false;
    }
    gb_sha256_init(&hasher);
    if (nonce != NULL && nonce_len > 0) {
        gb_sha256_update(&hasher, nonce, nonce_len);
    }
    gb_sha256_update(&hasher, challenge, 16);
    gb_sha256_final(&hasher, digest);
    return gb_p256_ecdsa_sign(credentials->private_scalar, digest, NULL,
                              signature);
}
