#include "gbcore/stack/qr/gb_qr.h"
#include "gbcore/stack/codec/gb_codec.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint16_t gb_crc16_ih(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (int b = 0; b < 8; b++) {
            if (crc & 0x8000) crc = (uint16_t)((crc << 1) ^ 0xD823);
            else crc = (uint16_t)(crc << 1);
        }
    }
    return (uint16_t)(crc ^ 0x4948);
}

bool gb_qr_validate_host(const char *host)
{
    if (!host) return false;
    size_t len = strlen(host);
    if (len == 0 || len > 255) return false;
    if (host[0] == ' ' || host[len - 1] == ' ') return false;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)host[i];
        if (c < 0x21 || c > 0x7E) return false;
        if (c == '/' || c == '?' || c == '#' || c == '@') return false;
    }
    return true;
}

static bool parse_ipv4(const char *host, uint8_t out[4])
{
    int part = 0;
    const char *p = host;
    while (part < 4) {
        const char *start = p;
        int value = 0;
        int digits = 0;
        while (*p >= '0' && *p <= '9') {
            value = value * 10 + (*p - '0');
            if (value > 255) return false;
            p++;
            digits++;
        }
        if (digits == 0 || digits > 3) return false;
        if (digits > 1 && start[0] == '0') return false;
        out[part++] = (uint8_t)value;
        if (part < 4) {
            if (*p != '.') return false;
            p++;
        }
    }
    return *p == '\0';
}

bool gb_qr_connection_hint_encode(const uint8_t vendor_did[8], const char *host,
                                  uint16_t port, char *out, size_t out_cap)
{
    if (!vendor_did || !gb_qr_validate_host(host) || port == 0 || !out) return false;
    uint8_t addr[4];
    bool ipv4 = parse_ipv4(host, addr);
    const uint8_t *addr_bytes = ipv4 ? addr : (const uint8_t *)host;
    size_t addr_len = ipv4 ? 4 : strlen(host);
    if (addr_len == 0 || addr_len > 255) return false;
    uint8_t bin[8 + 2 + 255 + 2];
    if (addr_len > 255) return false;
    size_t o = 0;
    memcpy(bin + o, vendor_did, 8); o += 8;
    bin[o++] = ipv4 ? 1 : 2;
    bin[o++] = (uint8_t)addr_len;
    memcpy(bin + o, addr_bytes, addr_len); o += addr_len;
    bin[o++] = (uint8_t)(port >> 8);
    bin[o++] = (uint8_t)port;
    char b64[400];
    size_t b64len = gb_base64_encode(bin, o, b64, true, false);
    if (b64len + 4 > out_cap) return false;
    memcpy(out, "v1.", 3);
    memcpy(out + 3, b64, b64len + 1);
    return true;
}

bool gb_qr_connection_hint_decode(const char *extension, uint8_t vendor_did[8],
                                  char *host, size_t host_cap, uint16_t *port)
{
    if (!extension || strncmp(extension, "v1.", 3) != 0) return false;
    const char *encoded = extension + 3;
    uint8_t bin[512];
    size_t len = 0;
    if (!gb_base64url_decode(encoded, strlen(encoded), bin, sizeof(bin), &len)) return false;
    if (len < 8 + 1 + 1 + 2) return false;
    uint8_t type = bin[8];
    uint8_t addr_len = bin[9];
    if (len != (size_t)8 + 1 + 1 + addr_len + 2) return false;
    if (type != 1 && type != 2) return false;
    uint16_t p = (uint16_t)(((uint16_t)bin[10 + addr_len] << 8) | bin[11 + addr_len]);
    if (p == 0) return false;
    char tmp[256];
    if (type == 1) {
        if (addr_len != 4) return false;
        snprintf(tmp, sizeof(tmp), "%u.%u.%u.%u", bin[10], bin[11], bin[12], bin[13]);
    } else {
        if (addr_len == 0) return false;
        memcpy(tmp, bin + 10, addr_len);
        tmp[addr_len] = '\0';
        if (!gb_utf8_valid((const uint8_t *)tmp, addr_len)) return false;
        if (!gb_qr_validate_host(tmp)) return false;
    }
    if (!gb_qr_validate_host(tmp)) return false;
    if (host && host_cap > 0) {
        if (strlen(tmp) + 1 > host_cap) return false;
        strcpy(host, tmp);
    }
    if (vendor_did) memcpy(vendor_did, bin, 8);
    if (port) *port = p;
    return true;
}

static bool unreserved_extension(const char *text)
{
    if (!text || !*text) return false;
    for (const char *p = text; *p; p++) {
        char c = *p;
        bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
                  (c >= 'a' && c <= 'z') || c == '-' || c == '.' || c == '_' || c == '~';
        if (!ok) return false;
    }
    return true;
}

static bool ascii_only(const char *text)
{
    for (const unsigned char *p = (const unsigned char *)text; *p; p++)
        if (*p >= 0x80) return false;
    return true;
}

static bool all_printable_ascii(const char *text, size_t max_len)
{
    size_t len = strlen(text);
    if (len == 0 || len > max_len) return false;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c < 0x20 || c > 0x7E) return false;
    }
    return true;
}

static bool build_e1_binary(const gb_qr *qr, gb_buf *bin)
{
    if (!qr || !bin) return false;
    if (qr->passcode_source == GB_PASSCODE_NO_OOB) return false;
    if (!gb_passcode_is_valid(qr->passcode)) return false;
    uint16_t capability = (qr->has_capability ? qr->capability : GB_CAP_SIMULATOR_DEFAULT) | GB_CAP_E1_REQUIRED;
    const uint8_t *vendor_id = qr->has_vendor_id ? qr->vendor_id : qr->did;
    if (memcmp(vendor_id, qr->did, 3) != 0) return false;
    char brand = qr->has_brand_id && qr->brand_id[0] ? qr->brand_id[0] : '0';
    if ((unsigned char)brand < 0x20 || (unsigned char)brand > 0x7E) return false;
    uint8_t desc[3] = { '0', '0', '0' };
    if (qr->has_description_code) memcpy(desc, qr->description_code, 3);

    const uint8_t *query = NULL;
    size_t query_len = 0;
    if (qr->has_query_id_data) {
        query = qr->query_id_data;
        query_len = qr->query_id_data_len;
    } else if (qr->has_query_id) {
        query = (const uint8_t *)qr->query_id;
        query_len = strlen(qr->query_id);
    }
    if (query_len > 32) return false;

    uint8_t header0 = (uint8_t)(((1u & 0x07u) << 5) | ((capability >> 11) & 0x1Fu));
    uint8_t header1 = (uint8_t)((capability >> 3) & 0xFFu);
    uint8_t header2 = (uint8_t)((capability & 0x07u) << 5);
    if (!gb_buf_append_byte(bin, header0) ||
        !gb_buf_append_byte(bin, header1) ||
        !gb_buf_append_byte(bin, header2) ||
        !gb_buf_append(bin, vendor_id, 3) ||
        !gb_buf_append_byte(bin, (uint8_t)brand) ||
        !gb_buf_append_byte(bin, (uint8_t)query_len) ||
        !gb_buf_append(bin, query, query_len) ||
        !gb_buf_append(bin, desc, 3) ||
        !gb_buf_append(bin, qr->passcode, 11)) return false;
    if (qr->has_manufacturer_data) {
        if (qr->manufacturer_data_len == 0 || qr->manufacturer_data_len > 255) return false;
        if (!gb_buf_append_byte(bin, (uint8_t)qr->manufacturer_data_len) ||
            !gb_buf_append(bin, qr->manufacturer_data, qr->manufacturer_data_len)) return false;
    }
    uint16_t crc = gb_crc16_ih(bin->data, bin->len);
    if (!gb_buf_append_byte(bin, (uint8_t)crc) ||
        !gb_buf_append_byte(bin, (uint8_t)(crc >> 8))) return false;
    return true;
}

bool gb_qr_encode(const gb_qr *qr, char *out, size_t out_cap)
{
    if (!qr || !out || out_cap == 0) return false;
    if (!gb_qr_validate_host(qr->host) || qr->port == 0) return false;
    gb_buf bin;
    gb_buf_init(&bin);
    if (!build_e1_binary(qr, &bin)) { gb_buf_free(&bin); return false; }
    char gb64[512];
    if (gb_base64_encode(bin.data, bin.len, gb64, true, false) >= sizeof(gb64)) { gb_buf_free(&bin); return false; }
    gb_buf_free(&bin);
    char ext[400];
    if (qr->has_vendor_extension && qr->vendor_extension[0]) {
        if (!unreserved_extension(qr->vendor_extension)) return false;
        if (strlen(qr->vendor_extension) >= sizeof(ext)) return false;
        strcpy(ext, qr->vendor_extension);
    } else {
        if (!gb_qr_connection_hint_encode(qr->did + 3, qr->host, qr->port,
                                          ext, sizeof(ext))) return false;
    }
    int n = snprintf(out, out_cap, "gb=%s&m=%s", gb64, ext);
    if (n < 0 || (size_t)n >= out_cap) return false;
    if ((size_t)n > GB_QR_MAX_LENGTH) return false;
    if (!ascii_only(out)) return false;
    return true;
}

bool gb_qr_encode_device(const uint8_t did[11], const char *host, uint16_t port,
                         const char *passcode, uint16_t capability,
                         const char *brand_id, const char *description_code,
                         const char *query_id, char *out, size_t out_cap)
{
    gb_qr qr;
    memset(&qr, 0, sizeof(qr));
    memcpy(qr.did, did, 11);
    if (!gb_qr_validate_host(host) || strlen(host) >= sizeof(qr.host)) return false;
    strcpy(qr.host, host);
    qr.port = port;
    if (!passcode || strlen(passcode) != 11) return false;
    strcpy(qr.passcode, passcode);
    qr.passcode_source = GB_PASSCODE_SCAN_PRODUCT_QR;
    qr.has_capability = true;
    qr.capability = capability;
    if (brand_id && brand_id[0]) {
        if (strlen(brand_id) != 1) return false;
        qr.has_brand_id = true;
        qr.brand_id[0] = brand_id[0];
        qr.brand_id[1] = '\0';
    }
    if (description_code && *description_code) {
        if (strlen(description_code) != 3) return false;
        qr.has_description_code = true;
        memcpy(qr.description_code, description_code, 3);
    }
    if (query_id && *query_id) {
        if (strlen(query_id) > 32) return false;
        qr.has_query_id = true;
        snprintf(qr.query_id, sizeof(qr.query_id), "%s", query_id);
    }
    return gb_qr_encode(&qr, out, out_cap);
}

/* ------------------------------------------------------------------ */
/* Parsing                                                             */
/* ------------------------------------------------------------------ */
typedef struct parsed_param {
    char key[32];
    char value[300];
} parsed_param;

static int hex_nib(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool parse_hex_exact(const char *text, uint8_t *out, size_t bytes)
{
    if (!text || strlen(text) != bytes * 2) return false;
    for (size_t i = 0; i < bytes; i++) {
        int h = hex_nib(text[i * 2]);
        int l = hex_nib(text[i * 2 + 1]);
        if (h < 0 || l < 0) return false;
        out[i] = (uint8_t)((h << 4) | l);
    }
    return true;
}

static bool parse_hex_range(const char *text, uint8_t *out, size_t out_cap,
                            size_t min_bytes, size_t max_bytes, size_t *out_len)
{
    if (!text) return false;
    size_t len = strlen(text);
    if (len == 0 || len % 2 != 0) return false;
    if (len / 2 < min_bytes || len / 2 > max_bytes || len / 2 > out_cap) return false;
    for (size_t i = 0; i < len / 2; i++) {
        int h = hex_nib(text[i * 2]);
        int l = hex_nib(text[i * 2 + 1]);
        if (h < 0 || l < 0) return false;
        out[i] = (uint8_t)((h << 4) | l);
    }
    *out_len = len / 2;
    return true;
}

static bool parse_port_strict(const char *text, uint16_t *port)
{
    if (!text || !*text) return false;
    size_t len = strlen(text);
    if (len > 5) return false;
    unsigned value = 0;
    for (size_t i = 0; i < len; i++) {
        if (text[i] < '0' || text[i] > '9') return false;
        value = value * 10 + (unsigned)(text[i] - '0');
    }
    if (value == 0 || value > 65535) return false;
    char normalized[8];
    snprintf(normalized, sizeof(normalized), "%u", value);
    if (strcmp(normalized, text) != 0) return false;
    *port = (uint16_t)value;
    return true;
}

static int percent_decode(const char *in, char *out, size_t cap)
{
    size_t o = 0;
    for (size_t i = 0; in[i]; i++) {
        char c = in[i];
        if (c == '%') {
            if (!in[i + 1] || !in[i + 2]) return -1;
            int h = hex_nib(in[i + 1]);
            int l = hex_nib(in[i + 2]);
            if (h < 0 || l < 0) return -1;
            c = (char)((h << 4) | l);
            i += 2;
        }
        if (o + 1 >= cap) return -1;
        out[o++] = c;
    }
    out[o] = '\0';
    return 0;
}

static bool parse_query_params(const char *text, parsed_param *params, int max_params, int *out_count)
{
    if (!text || !*text) return false;
    int count = 0;
    const char *p = text;
    while (1) {
        const char *amp = strchr(p, '&');
        size_t part_len = amp ? (size_t)(amp - p) : strlen(p);
        if (part_len == 0) return false;
        const char *eq = memchr(p, '=', part_len);
        if (!eq) return false;
        size_t key_len = (size_t)(eq - p);
        size_t val_len = part_len - key_len - 1;
        if (key_len == 0 || key_len >= sizeof(params[0].key) || val_len >= sizeof(params[0].value))
            return false;
        if (count >= max_params) return false;
        memcpy(params[count].key, p, key_len);
        params[count].key[key_len] = '\0';
        char rawval[300];
        memcpy(rawval, eq + 1, val_len);
        rawval[val_len] = '\0';
        if (percent_decode(rawval, params[count].value, sizeof(params[count].value)) != 0)
            return false;
        for (int i = 0; i < count; i++)
            if (strcmp(params[i].key, params[count].key) == 0) return false;
        count++;
        if (!amp) break;
        p = amp + 1;
    }
    *out_count = count;
    return true;
}

static const char *find_param(const parsed_param *params, int count, const char *key)
{
    for (int i = 0; i < count; i++)
        if (strcmp(params[i].key, key) == 0) return params[i].value;
    return NULL;
}

static bool parse_minimal_fields(const parsed_param *params, int count, gb_qr *out)
{
    const char *did = find_param(params, count, "did");
    const char *host = find_param(params, count, "host");
    const char *port = find_param(params, count, "port");
    const char *psrc = find_param(params, count, "psrc");
    const char *ps = find_param(params, count, "ps");
    if (!did || !host || !port || !psrc) return false;
    if (!parse_hex_exact(did, out->did, 11)) return false;
    if (!gb_qr_validate_host(host) || strlen(host) >= sizeof(out->host)) return false;
    strcpy(out->host, host);
    if (!parse_port_strict(port, &out->port)) return false;
    if (strlen(psrc) != 2) return false;
    int hi = hex_nib(psrc[0]);
    int lo = hex_nib(psrc[1]);
    if (hi < 0 || lo < 0) return false;
    uint8_t source = (uint8_t)((hi << 4) | lo);
    if (source != GB_PASSCODE_STATIC && source != GB_PASSCODE_PRODUCT_DYNAMIC_PIN &&
        source != GB_PASSCODE_CONFIG_DYNAMIC_PIN && source != GB_PASSCODE_SCAN_PRODUCT_QR &&
        source != GB_PASSCODE_SCAN_CONFIG_QR && source != GB_PASSCODE_NFC &&
        source != GB_PASSCODE_NO_OOB) return false;
    out->passcode_source = source;
    if (source == GB_PASSCODE_NO_OOB) {
        if (ps && *ps) return false;
        out->passcode[0] = '\0';
    } else {
        if (!ps || strlen(ps) != 11) return false;
        for (int i = 0; i < 11; i++)
            if (ps[i] < '0' || ps[i] > '9') return false;
        memcpy(out->passcode, ps, 11);
        out->passcode[11] = '\0';
    }
    return true;
}

static bool ascii_case_starts_with(const char *text, const char *prefix)
{
    for (size_t i = 0; prefix[i]; i++) {
        unsigned char a = (unsigned char)text[i];
        unsigned char b = (unsigned char)prefix[i];
        if (!a) return false;
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (unsigned char)(b - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}

static bool parse_legacy_text(const char *trimmed, gb_qr *out)
{
    const char *sep = strstr(trimmed, "://");
    if (!sep) return false;
    size_t scheme_len = (size_t)(sep - trimmed);
    bool is_gb = scheme_len == 2 && ascii_case_starts_with(trimmed, "gb");
    bool is_legacy = scheme_len == 11 && ascii_case_starts_with(trimmed, "gb-t-46456");
    if (!is_gb && !is_legacy) return false;
    const char *rest = sep + 3;
    const char *q = strchr(rest, '?');
    if (!q) return false;
    const char *host_action = rest;
    size_t host_len = (size_t)(q - rest);
    if (is_gb) {
        if (host_len != 0) return false;
    } else {
        if (host_len != 3 || strncmp(host_action, "add", 3) != 0) return false;
    }
    if (strchr(q + 1, '#') != NULL) return false;
    parsed_param params[32];
    int count = 0;
    if (!parse_query_params(q + 1, params, 32, &count)) return false;
    if (is_gb) return parse_minimal_fields(params, count, out);

    const char *version = find_param(params, count, "v");
    if (!version) return false;
    if (strcmp(version, "2") != 0 && strcmp(version, "1") != 0) return false;
    if (!parse_minimal_fields(params, count, out)) return false;
    if (strcmp(version, "1") == 0) {
        const char *cap = find_param(params, count, "cap");
        const char *cat = find_param(params, count, "cat");
        const char *catcode = find_param(params, count, "catcode");
        const char *model = find_param(params, count, "model");
        const char *piq = find_param(params, count, "piq");
        if (!cap || !cat || !catcode || !model || !piq) return false;
        if (strlen(cap) != 4) return false;
        unsigned capval = 0;
        for (int i = 0; i < 4; i++) {
            int n = hex_nib(cap[i]);
            if (n < 0) return false;
            capval = (capval << 4) | (unsigned)n;
        }
        out->has_capability = true;
        out->capability = (uint16_t)capval;
        if (strlen(cat) != 2) return false;
        for (int i = 0; i < 2; i++)
            if (!isalnum((unsigned char)cat[i])) return false;
        out->has_category_id = true;
        out->category_id[0] = cat[0];
        out->category_id[1] = cat[1];
        out->category_id[2] = '\0';
        if (!parse_hex_exact(catcode, out->category_code, 3)) return false;
        out->has_category_code = true;
        if (!parse_hex_range(model, out->model_id, sizeof(out->model_id), 1, 64, &out->model_id_len))
            return false;
        out->has_model_id = true;
        if (!all_printable_ascii(piq, 64)) return false;
        out->has_query_id = true;
        snprintf(out->query_id, sizeof(out->query_id), "%s", piq);
        const char *type = find_param(params, count, "type");
        if (type) {
            size_t tl = strlen(type);
            if (tl == 0 || tl >= sizeof(out->type_urn)) return false;
            strcpy(out->type_urn, type);
            out->has_type_urn = true;
        }
    }
    return true;
}

static bool parse_e1_payload(const uint8_t *bytes, size_t len, gb_qr *out)
{
    if (len < 24) return false;
    uint8_t version = (uint8_t)((bytes[0] >> 5) & 0x07);
    uint16_t capability = (uint16_t)(((uint16_t)(bytes[0] & 0x1F) << 11) |
                                     ((uint16_t)bytes[1] << 3) |
                                     (uint16_t)((bytes[2] >> 5) & 0x07));
    if ((bytes[2] & 0x1F) != 0) return false;
    if (version != 1) return false;
    if ((capability & GB_CAP_E1_REQUIRED) != GB_CAP_E1_REQUIRED) return false;
    size_t off = 3;
    uint8_t vendor[3];
    memcpy(vendor, bytes + off, 3); off += 3;
    uint8_t brand = bytes[off++];
    if (brand < 0x20 || brand > 0x7E) return false;
    uint8_t qlen = bytes[off++];
    if (qlen > 32) return false;
    if (off + qlen + 3 + 11 + 2 > len) return false;
    const uint8_t *query = bytes + off; off += qlen;
    uint8_t desc[3];
    memcpy(desc, bytes + off, 3); off += 3;
    char passcode[12];
    memcpy(passcode, bytes + off, 11);
    passcode[11] = '\0';
    off += 11;
    if (!gb_passcode_is_valid(passcode)) return false;
    bool has_manu = false;
    const uint8_t *manu = NULL;
    size_t manu_len = 0;
    size_t remaining = len - off;
    if (remaining == 2) {
        has_manu = false;
    } else {
        if (remaining < 3) return false;
        uint8_t mlen = bytes[off++];
        if (mlen == 0 || remaining != (size_t)1 + mlen + 2) return false;
        manu = bytes + off;
        manu_len = mlen;
        off += mlen;
        has_manu = true;
    }
    if (len != off + 2) return false;
    uint16_t expected = gb_crc16_ih(bytes, off);
    uint16_t actual = (uint16_t)(bytes[off] | ((uint16_t)bytes[off + 1] << 8));
    if (expected != actual) return false;

    memset(out, 0, sizeof(*out));
    out->has_format_version = true;
    out->format_version = version;
    out->has_capability = true;
    out->capability = capability;
    out->has_vendor_id = true;
    memcpy(out->vendor_id, vendor, 3);
    out->has_brand_id = true;
    out->brand_id[0] = (char)brand;
    out->brand_id[1] = '\0';
    out->has_description_code = true;
    memcpy(out->description_code, desc, 3);
    out->has_query_id_data = true;
    out->query_id_data_len = qlen;
    if (qlen) memcpy(out->query_id_data, query, qlen);
    if (qlen > 0 && qlen <= 64) {
        bool printable = true;
        for (size_t i = 0; i < qlen; i++) {
            if (query[i] < 0x20 || query[i] > 0x7E) {
                printable = false;
                break;
            }
        }
        if (printable) {
            memcpy(out->query_id, query, qlen);
            out->query_id[qlen] = '\0';
            out->has_query_id = true;
        }
    }
    memcpy(out->passcode, passcode, 12);
    out->passcode_source = GB_PASSCODE_SCAN_PRODUCT_QR;
    if (has_manu) {
        out->has_manufacturer_data = true;
        memcpy(out->manufacturer_data, manu, manu_len);
        out->manufacturer_data_len = manu_len;
    }
    return true;
}

static bool parse_e1_text(const char *trimmed, gb_qr *out)
{
    if (!ascii_only(trimmed)) return false;
    if (strlen(trimmed) == 0 || strlen(trimmed) > GB_QR_MAX_LENGTH) return false;
    const char *param_text = trimmed;
    if (strlen(trimmed) >= 8 && ascii_case_starts_with(trimmed, "https://")) {
        const char *hash = strchr(trimmed, '#');
        if (!hash || !hash[1]) return false;
        if (strchr(hash + 1, '#') != NULL) return false;
        /* Require a non-empty host before '#'. */
        const char *host_start = trimmed + 8;
        if (host_start == hash) return false;
        char base[200];
        size_t base_len = (size_t)(hash - trimmed);
        if (base_len >= sizeof(base)) return false;
        memcpy(base, trimmed, base_len);
        base[base_len] = '\0';
        if (strchr(base, '@') != NULL) return false;
        param_text = hash + 1;
    } else if (strstr(trimmed, "://") != NULL) {
        return false;
    } else if (trimmed[0] == '?') {
        return false;
    }
    if (strncmp(param_text, "gb=", 3) != 0 && strncmp(param_text, "m=", 2) != 0)
        return false;
    parsed_param params[4];
    int count = 0;
    if (!parse_query_params(param_text, params, 4, &count)) return false;
    if (count < 1 || count > 2) return false;
    if (strcmp(params[0].key, "gb") != 0) return false;
    const char *gb_value = params[0].value;
    const char *m_value = count == 2 ? find_param(params, count, "m") : NULL;
    if (count == 2 && !m_value) return false;
    if (m_value && !unreserved_extension(m_value)) return false;

    uint8_t bin[512];
    size_t bin_len = 0;
    if (!gb_base64url_decode(gb_value, strlen(gb_value), bin, sizeof(bin), &bin_len))
        return false;
    gb_qr payload;
    memset(&payload, 0, sizeof(payload));
    if (!parse_e1_payload(bin, bin_len, &payload)) return false;
    if (!m_value) return false;
    uint8_t vendor_did[8];
    char host[256];
    uint16_t port = 0;
    if (!gb_qr_connection_hint_decode(m_value, vendor_did, host, sizeof(host), &port))
        return false;
    payload.passcode_source = GB_PASSCODE_SCAN_PRODUCT_QR;
    memcpy(payload.did, payload.vendor_id, 3);
    memcpy(payload.did + 3, vendor_did, 8);
    strcpy(payload.host, host);
    payload.port = port;
    payload.has_vendor_extension = false;
    *out = payload;
    return true;
}

bool gb_qr_parse(const char *text, gb_qr *out)
{
    if (!text || !out) return false;
    char trimmed[1024];
    const char *start = text;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') start++;
    size_t len = strlen(start);
    while (len > 0 && (start[len - 1] == ' ' || start[len - 1] == '\t' ||
                       start[len - 1] == '\r' || start[len - 1] == '\n')) len--;
    if (len == 0 || len >= sizeof(trimmed)) return false;
    memcpy(trimmed, start, len);
    trimmed[len] = '\0';

    memset(out, 0, sizeof(*out));
    if (strstr(trimmed, "://") != NULL) {
        if (ascii_case_starts_with(trimmed, "https://")) {
            return parse_e1_text(trimmed, out);
        }
        return parse_legacy_text(trimmed, out);
    }
    return parse_e1_text(trimmed, out);
}
