#include "gbcore/stack/mdns/gb_mdns.h"

#include <stdio.h>
#include <string.h>

#define DNS_TYPE_A 1u
#define DNS_TYPE_PTR 12u
#define DNS_TYPE_TXT 16u
#define DNS_TYPE_SRV 33u
#define DNS_TYPE_ANY 255u

#define DNS_CLASS_IN 1u
#define DNS_CLASS_CACHE_FLUSH 0x8000u
#define DNS_FLAGS_RESPONSE 0x8400u /* QR + AA */
#define DNS_MAX_LABELS 128u

#define DNS_ANSWER_PTR (1u << 0)
#define DNS_ANSWER_SRV (1u << 1)
#define DNS_ANSWER_TXT (1u << 2)
#define DNS_ANSWER_A (1u << 3)
#define DNS_ANSWER_META (1u << 4)
#define DNS_ADDITIONAL_SRV (1u << 5)
#define DNS_ADDITIONAL_TXT (1u << 6)
#define DNS_ADDITIONAL_A (1u << 7)

#define DNS_MAX_QDCOUNT 64u

/* ------------------------------------------------------------------ */
/* TXT record encoding (RFC 6763 §6)                                   */
/* ------------------------------------------------------------------ */

static void txt_add_entry(gb_mdns_advertisement *adv, const char *key,
                          const char *value, size_t max_value_len)
{
    if (!adv || !key || !value) return;
    size_t value_len = strlen(value);
    if (value_len > max_value_len) value_len = max_value_len;
    char line[256];
    int head = snprintf(line, sizeof(line), "%s=", key);
    if (head < 0) return;
    size_t head_len = (size_t)head;
    if (head_len > 255u) head_len = 255u;
    size_t copy = value_len;
    if (copy > 255u - head_len) copy = 255u - head_len;
    if (copy > sizeof(line) - 1u - head_len) copy = sizeof(line) - 1u - head_len;
    if (copy > 0) memcpy(line + head_len, value, copy);
    size_t entry_len = head_len + copy;
    size_t avail = sizeof(adv->txt) - (size_t)adv->txt_len;
    if (avail < entry_len + 1u) return;
    adv->txt[adv->txt_len] = (uint8_t)entry_len;
    if (entry_len > 0) memcpy(adv->txt + adv->txt_len + 1u, line, entry_len);
    adv->txt_len = (uint16_t)(adv->txt_len + 1u + entry_len);
}

static void txt_add_uint(gb_mdns_advertisement *adv, const char *key,
                         uint32_t value)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%u", (unsigned)value);
    txt_add_entry(adv, key, buf, 15u);
}

bool gb_mdns_advertisement_from_server(const gb_server *server, uint16_t port,
                                       const uint8_t ipv4[4],
                                       gb_mdns_advertisement *out)
{
    if (!server || !out) return false;
    memset(out, 0, sizeof(*out));
    out->kind = GB_MDNS_KIND_NONE;

    gb_server_snapshot snap;
    gb_server_snapshot_get(server, 0, &snap);
    if (snap.acl_count > 0) {
        out->kind = GB_MDNS_KIND_ASSOCIATED;
    } else if (snap.window_open) {
        out->kind = GB_MDNS_KIND_UNASSOCIATED;
    } else {
        return false;
    }
    const gb_server_config *config = gb_server_get_config(server);
    if (!config) {
        out->kind = GB_MDNS_KIND_NONE;
        return false;
    }

    out->port = port;
    if (ipv4) memcpy(out->ipv4, ipv4, sizeof(out->ipv4));
    gb_hex_encode(config->did, sizeof(config->did), out->instance_name, false);
    char host_hex[16];
    gb_hex_encode(config->did + sizeof(config->did) - 6u, 6u, host_hex, false);
    snprintf(out->host_name, sizeof(out->host_name), "%s.local", host_hex);

    if (out->kind == GB_MDNS_KIND_UNASSOCIATED) {
        snprintf(out->service_type, sizeof(out->service_type), "%s",
                 GB_MDNS_SERVICE_UNASSOCIATED);
        txt_add_uint(out, "Version", config->broadcast_version);
        txt_add_entry(out, "DeviceID", out->instance_name, 63u);
        txt_add_entry(out, "BrandID", config->brand_id, 63u);
        txt_add_entry(out, "CategoryID", config->category_id, 63u);
        txt_add_entry(out, "DescriptionCode", config->description_code, 63u);
        txt_add_uint(out, "Capability", config->capability);
        txt_add_entry(out, "ProductInfoQueryID", config->product_info_query_id, 255u);
        if (config->extend_data[0] != '\0') {
            txt_add_entry(out, "ExtendData", config->extend_data, 64u);
        }
    } else {
        snprintf(out->service_type, sizeof(out->service_type), "%s",
                 GB_MDNS_SERVICE_ASSOCIATED);
        size_t model_len = config->model_id_len;
        if (model_len > sizeof(config->model_id)) model_len = sizeof(config->model_id);
        char model_hex[129];
        gb_hex_encode(config->model_id, model_len, model_hex, false);
        txt_add_uint(out, "Version", config->broadcast_version);
        txt_add_uint(out, "Capability", config->associated_capability);
        txt_add_entry(out, "ProductInfoQueryID", config->product_info_query_id, 255u);
        txt_add_entry(out, "ModelID", model_hex, 127u);
        txt_add_uint(out, "HeartbeatPeriod", config->heartbeat_period);
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* DNS wire writer                                                    */
/* ------------------------------------------------------------------ */

typedef struct dns_writer {
    uint8_t *data;
    size_t cap;
    size_t len;
    bool ok;
} dns_writer;

static void writer_byte(dns_writer *w, uint8_t value)
{
    if (!w->ok || w->len >= w->cap) {
        w->ok = false;
        return;
    }
    w->data[w->len++] = value;
}

static void writer_u16(dns_writer *w, uint16_t value)
{
    writer_byte(w, (uint8_t)(value >> 8));
    writer_byte(w, (uint8_t)(value & 0xFFu));
}

static void writer_u32(dns_writer *w, uint32_t value)
{
    writer_byte(w, (uint8_t)(value >> 24));
    writer_byte(w, (uint8_t)((value >> 16) & 0xFFu));
    writer_byte(w, (uint8_t)((value >> 8) & 0xFFu));
    writer_byte(w, (uint8_t)(value & 0xFFu));
}

static void writer_bytes(dns_writer *w, const uint8_t *data, size_t len)
{
    if (!w->ok) return;
    if (len > w->cap - w->len) {
        w->ok = false;
        return;
    }
    if (len > 0) memcpy(w->data + w->len, data, len);
    w->len += len;
}

static size_t name_encoded_len(const char *name)
{
    size_t len = 1u;
    const char *p = name;
    while (p && *p) {
        const char *dot = strchr(p, '.');
        size_t label_len = dot ? (size_t)(dot - p) : strlen(p);
        if (label_len > 63u) label_len = 63u;
        if (label_len > 0) len += 1u + label_len;
        if (!dot) break;
        p = dot + 1;
    }
    return len;
}

static void writer_name(dns_writer *w, const char *name)
{
    const char *p = name;
    while (p && *p) {
        const char *dot = strchr(p, '.');
        size_t label_len = dot ? (size_t)(dot - p) : strlen(p);
        if (label_len > 63u) label_len = 63u;
        if (label_len > 0) {
            writer_byte(w, (uint8_t)label_len);
            writer_bytes(w, (const uint8_t *)p, label_len);
        }
        if (!dot) break;
        p = dot + 1;
    }
    writer_byte(w, 0u);
}

static void writer_header(dns_writer *w, uint16_t ancount, uint16_t arcount)
{
    writer_u16(w, 0u); /* multicast responses carry ID 0 (RFC 6762 §6) */
    writer_u16(w, DNS_FLAGS_RESPONSE);
    writer_u16(w, 0u);
    writer_u16(w, ancount);
    writer_u16(w, 0u);
    writer_u16(w, arcount);
}

static void writer_record_start(dns_writer *w, const char *name, uint16_t type,
                                uint16_t rr_class, uint32_t ttl,
                                uint16_t rdlength)
{
    writer_name(w, name);
    writer_u16(w, type);
    writer_u16(w, rr_class);
    writer_u32(w, ttl);
    writer_u16(w, rdlength);
}

static void write_ptr_record(dns_writer *w, const char *name, const char *target,
                             uint32_t ttl)
{
    uint16_t rdlen = (uint16_t)name_encoded_len(target);
    writer_record_start(w, name, DNS_TYPE_PTR, DNS_CLASS_IN, ttl, rdlen);
    writer_name(w, target);
}

static void write_srv_record(dns_writer *w, const gb_mdns_advertisement *adv,
                             const char *instance_fqdn, uint32_t ttl)
{
    uint16_t rdlen = (uint16_t)(6u + name_encoded_len(adv->host_name));
    writer_record_start(w, instance_fqdn, DNS_TYPE_SRV,
                        (uint16_t)(DNS_CLASS_IN | DNS_CLASS_CACHE_FLUSH), ttl,
                        rdlen);
    writer_u16(w, 0u);
    writer_u16(w, 0u);
    writer_u16(w, adv->port);
    writer_name(w, adv->host_name);
}

static void write_txt_record(dns_writer *w, const gb_mdns_advertisement *adv,
                             const char *instance_fqdn, uint32_t ttl)
{
    size_t len = adv->txt_len;
    writer_record_start(w, instance_fqdn, DNS_TYPE_TXT,
                        (uint16_t)(DNS_CLASS_IN | DNS_CLASS_CACHE_FLUSH), ttl,
                        (uint16_t)(len > 0 ? len : 1u));
    if (len > 0) {
        writer_bytes(w, adv->txt, len);
    } else {
        writer_byte(w, 0u);
    }
}

static void write_a_record(dns_writer *w, const gb_mdns_advertisement *adv,
                           uint32_t ttl)
{
    writer_record_start(w, adv->host_name, DNS_TYPE_A,
                        (uint16_t)(DNS_CLASS_IN | DNS_CLASS_CACHE_FLUSH), ttl,
                        4u);
    writer_bytes(w, adv->ipv4, sizeof(adv->ipv4));
}

/* ------------------------------------------------------------------ */
/* Query decoding                                                     */
/* ------------------------------------------------------------------ */

static bool dns_read_name(const uint8_t *msg, size_t msg_len, size_t *offset,
                          char *out, size_t out_cap)
{
    size_t pos = *offset;
    size_t end_offset = 0;
    size_t out_len = 0;
    size_t steps = 0;
    bool jumped = false;
    for (;;) {
        if (pos >= msg_len || steps >= DNS_MAX_LABELS) return false;
        uint8_t len = msg[pos];
        if ((len & 0xC0u) == 0xC0u) {
            if (pos + 1u >= msg_len) return false;
            uint16_t ptr = (uint16_t)(((uint16_t)(len & 0x3Fu) << 8) | msg[pos + 1u]);
            if (!jumped) {
                end_offset = pos + 2u;
                jumped = true;
            }
            if (ptr >= msg_len) return false;
            pos = ptr;
            steps++;
        } else if ((len & 0xC0u) != 0) {
            return false; /* reserved label type */
        } else if (len == 0) {
            pos += 1u;
            if (!jumped) end_offset = pos;
            break;
        } else {
            if (pos + 1u + len > msg_len) return false;
            if (out && out_cap > 0) {
                size_t need = (out_len > 0 ? 1u : 0u) + len;
                if (out_len + need + 1u > out_cap) return false;
                if (out_len > 0) out[out_len++] = '.';
                memcpy(out + out_len, msg + pos + 1u, len);
                out_len += len;
            }
            pos += 1u + len;
            steps++;
        }
    }
    if (out && out_cap > 0) out[out_len] = '\0';
    *offset = end_offset;
    return true;
}

static char ascii_lower(char c)
{
    if (c >= 'A' && c <= 'Z') return (char)(c - 'A' + 'a');
    return c;
}

static bool name_equal_ci(const char *a, const char *b)
{
    if (!a || !b) return false;
    while (*a && *b) {
        if (ascii_lower(*a) != ascii_lower(*b)) return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool ipv4_present(const gb_mdns_advertisement *adv)
{
    for (size_t i = 0; i < sizeof(adv->ipv4); i++) {
        if (adv->ipv4[i] != 0) return true;
    }
    return false;
}

static bool advertisement_names(const gb_mdns_advertisement *adv,
                                char *service_fqdn, size_t service_cap,
                                char *instance_fqdn, size_t instance_cap)
{
    if (!adv || adv->kind == GB_MDNS_KIND_NONE) return false;
    if (!adv->service_type[0] || !adv->instance_name[0] || !adv->host_name[0])
        return false;
    int s = snprintf(service_fqdn, service_cap, "%s.local", adv->service_type);
    int i = snprintf(instance_fqdn, instance_cap, "%s.%s.local",
                     adv->instance_name, adv->service_type);
    return s > 0 && (size_t)s < service_cap && i > 0 && (size_t)i < instance_cap;
}

static uint16_t count_bits(unsigned mask)
{
    uint16_t count = 0;
    for (unsigned i = 0; i < 16u; i++) {
        if (mask & (1u << i)) count++;
    }
    return count;
}

size_t gb_mdns_encode_response(const gb_mdns_advertisement *adv,
                               const uint8_t *query, size_t query_len,
                               uint8_t *out, size_t out_cap)
{
    if (!adv || !query || !out || out_cap == 0) return 0;
    if (query_len < 12u) return 0;
    uint16_t flags = (uint16_t)(((uint16_t)query[2] << 8) | query[3]);
    if ((flags & 0x8000u) != 0) return 0; /* response, not a query */
    if ((flags & 0x7800u) != 0) return 0; /* opcode must be QUERY */
    uint16_t qdcount = (uint16_t)(((uint16_t)query[4] << 8) | query[5]);
    if (qdcount == 0) return 0;
    if (qdcount > DNS_MAX_QDCOUNT) qdcount = DNS_MAX_QDCOUNT;

    char service_fqdn[64];
    char instance_fqdn[128];
    if (!advertisement_names(adv, service_fqdn, sizeof(service_fqdn),
                             instance_fqdn, sizeof(instance_fqdn)))
        return 0;
    bool has_a = ipv4_present(adv);

    unsigned answers = 0;
    unsigned additional = 0;
    size_t offset = 12u;
    for (uint16_t i = 0; i < qdcount; i++) {
        char qname[256];
        if (!dns_read_name(query, query_len, &offset, qname, sizeof(qname))) break;
        if (offset + 4u > query_len) break;
        uint16_t qtype = (uint16_t)(((uint16_t)query[offset] << 8) | query[offset + 1u]);
        uint16_t qclass = (uint16_t)(((uint16_t)query[offset + 2u] << 8) | query[offset + 3u]);
        offset += 4u;
        if ((qclass & 0x7FFFu) != DNS_CLASS_IN) continue; /* ignore QU bit */
        bool any = qtype == DNS_TYPE_ANY;
        if (name_equal_ci(qname, service_fqdn)) {
            if (qtype == DNS_TYPE_PTR || any) {
                answers |= DNS_ANSWER_PTR;
                additional |= DNS_ADDITIONAL_SRV | DNS_ADDITIONAL_TXT;
                if (has_a) additional |= DNS_ADDITIONAL_A;
            }
        } else if (name_equal_ci(qname, instance_fqdn)) {
            if (qtype == DNS_TYPE_SRV || any) {
                answers |= DNS_ANSWER_SRV;
                if (any) answers |= DNS_ANSWER_TXT;
                if (has_a) additional |= DNS_ADDITIONAL_A;
            } else if (qtype == DNS_TYPE_TXT) {
                answers |= DNS_ANSWER_TXT;
                if (has_a) additional |= DNS_ADDITIONAL_A;
            }
        } else if (has_a && name_equal_ci(qname, adv->host_name)) {
            if (qtype == DNS_TYPE_A || any) answers |= DNS_ANSWER_A;
        } else if (name_equal_ci(qname, "_services._dns-sd._udp.local")) {
            if (qtype == DNS_TYPE_PTR || any) answers |= DNS_ANSWER_META;
        }
    }
    if (answers == 0) return 0;

    dns_writer w;
    w.data = out;
    w.cap = out_cap;
    w.len = 0;
    w.ok = true;
    writer_header(&w, count_bits(answers), count_bits(additional));
    uint32_t ttl = GB_MDNS_TTL_SEC;
    if (answers & DNS_ANSWER_PTR)
        write_ptr_record(&w, service_fqdn, instance_fqdn, ttl);
    if (answers & DNS_ANSWER_META)
        write_ptr_record(&w, "_services._dns-sd._udp.local", service_fqdn, ttl);
    if (answers & DNS_ANSWER_SRV)
        write_srv_record(&w, adv, instance_fqdn, ttl);
    if (answers & DNS_ANSWER_TXT)
        write_txt_record(&w, adv, instance_fqdn, ttl);
    if (answers & DNS_ANSWER_A)
        write_a_record(&w, adv, ttl);
    if (additional & DNS_ADDITIONAL_SRV)
        write_srv_record(&w, adv, instance_fqdn, ttl);
    if (additional & DNS_ADDITIONAL_TXT)
        write_txt_record(&w, adv, instance_fqdn, ttl);
    if (additional & DNS_ADDITIONAL_A)
        write_a_record(&w, adv, ttl);
    return w.ok ? w.len : 0;
}

static size_t encode_unsolicited(const gb_mdns_advertisement *adv,
                                 uint8_t *out, size_t out_cap, uint32_t ttl)
{
    if (!adv || !out || out_cap == 0) return 0;
    char service_fqdn[64];
    char instance_fqdn[128];
    if (!advertisement_names(adv, service_fqdn, sizeof(service_fqdn),
                             instance_fqdn, sizeof(instance_fqdn)))
        return 0;
    bool has_a = ipv4_present(adv);
    dns_writer w;
    w.data = out;
    w.cap = out_cap;
    w.len = 0;
    w.ok = true;
    writer_header(&w, (uint16_t)(has_a ? 4u : 3u), 0u);
    write_ptr_record(&w, service_fqdn, instance_fqdn, ttl);
    write_srv_record(&w, adv, instance_fqdn, ttl);
    write_txt_record(&w, adv, instance_fqdn, ttl);
    if (has_a) write_a_record(&w, adv, ttl);
    return w.ok ? w.len : 0;
}

size_t gb_mdns_encode_announcement(const gb_mdns_advertisement *adv,
                                   uint8_t *out, size_t out_cap)
{
    return encode_unsolicited(adv, out, out_cap, GB_MDNS_TTL_SEC);
}

size_t gb_mdns_encode_goodbye(const gb_mdns_advertisement *adv,
                              uint8_t *out, size_t out_cap)
{
    return encode_unsolicited(adv, out, out_cap, 0u);
}
