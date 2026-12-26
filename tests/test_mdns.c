#include "test_util.h"

#include "gbcore/stack/mdns/gb_mdns.h"
#include "gbcore/stack/server/gb_server.h"

#include <gbcore/model/gb_model.h>

#include <stdlib.h>
#include <string.h>

#define TEST_DID_HEX "0123456789abcdef103254"
#define TEST_HOST_NAME "abcdef103254.local"
#define TEST_INSTANCE_ISP TEST_DID_HEX "._ISp._udp.local"
#define TEST_INSTANCE_ISO TEST_DID_HEX "._ISo._udp.local"
#define TEST_SERVICE_ISP "_ISp._udp.local"
#define TEST_SERVICE_ISO "_ISo._udp.local"
#define TEST_META "_services._dns-sd._udp.local"

#define DNS_A 1u
#define DNS_PTR 12u
#define DNS_TXT 16u
#define DNS_SRV 33u
#define DNS_ANY 255u

static const uint8_t k_test_ipv4[4] = { 192, 168, 1, 50 };

static gb_server_config g_config;

/* ------------------------------------------------------------------ */
/* Minimal product + server harness                                    */
/* ------------------------------------------------------------------ */

static GbProperty *make_property(uint16_t iid, const char *slug, uint32_t uuid,
                                 GbFormat format, GbAccess access,
                                 const char *description, const char *type_urn)
{
    GbProperty *property = GbProperty_NewInstance(
        iid, "gb-t-46456", slug, uuid, "mdnstest", format, access, NULL);
    if (!property) return NULL;
    GbProperty_SetTypeUrn(property, type_urn);
    GbProperty_SetDescription(property, description);
    return property;
}

static GbProduct *make_test_product(void)
{
    GbProduct *product = GbProduct_New();
    if (!product) return NULL;
    GbProduct_SetTypeUrn(product,
        "urn:gb-t-46456:device:misc:00000000:gb:mdnstest:1");
    GbProduct_SetDescription(product, "mDNS test device");

    GbService *service = GbService_NewInstance(2, "gb-t-46456", "dimmer-light",
                                               0x6b, "mdnstest");
    if (!service) {
        GbProduct_Delete(product);
        return NULL;
    }
    GbService_SetTypeUrn(service,
        "urn:gb-t-46456:service:dimmer-light:0000006b:gb:mdnstest:1");
    GbService_SetDescription(service, "Dimmer light");
    if (GbList_AddTail(&product->device.services, service) == NULL) {
        GbService_Delete(service);
        GbProduct_Delete(product);
        return NULL;
    }

    GbProperty *power = make_property(
        1, "power", 0x6e, GB_MODEL_FORMAT_BOOL,
        GB_ACCESS_READ | GB_ACCESS_NOTIFY, "Power",
        "urn:gb-t-46456:property:power:0000006e:gb:mdnstest:1");
    if (!power || GbList_AddTail(&service->properties, power) == NULL) {
        if (power) GbProperty_Delete(power);
        GbProduct_Delete(product);
        return NULL;
    }
    return product;
}

static void discard_send(void *user, const gb_peer *to,
                         const uint8_t *data, size_t len)
{
    (void)user; (void)to; (void)data; (void)len;
}

static gb_server_config make_config(void)
{
    gb_server_config config;
    gb_server_config_init(&config);
    static const uint8_t did[11] = {
        0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0x10, 0x32, 0x54
    };
    memcpy(config.did, did, sizeof(did));
    snprintf(config.brand_id, sizeof(config.brand_id), "7");
    snprintf(config.category_id, sizeof(config.category_id), "15");
    snprintf(config.description_code, sizeof(config.description_code), "003");
    static const uint8_t model_id[3] = { 0xab, 0xcd, 0x01 };
    memcpy(config.model_id, model_id, sizeof(model_id));
    config.model_id_len = sizeof(model_id);
    snprintf(config.product_info_query_id,
             sizeof(config.product_info_query_id), "P1000");
    config.heartbeat_period = 30;
    config.broadcast_version = 1;
    config.capability = 0x061Cu;
    config.associated_capability = 0x03u;
    snprintf(config.extend_data, sizeof(config.extend_data), "EXT123456");
    config.association_window_initially_open = true;
    config.association_window_duration_sec = 600;
    return config;
}

static gb_server *create_server(const gb_server_config *config,
                                const GbProduct *product)
{
    return gb_server_create(config, product, NULL, discard_send);
}

/* ------------------------------------------------------------------ */
/* TXT assertion helpers                                               */
/* ------------------------------------------------------------------ */

static size_t build_txt(uint8_t *out, size_t cap, const char *const *entries,
                        size_t count)
{
    size_t len = 0;
    for (size_t i = 0; i < count; i++) {
        size_t entry_len = strlen(entries[i]);
        if (entry_len > 255u || len + 1u + entry_len > cap) return 0;
        out[len++] = (uint8_t)entry_len;
        memcpy(out + len, entries[i], entry_len);
        len += entry_len;
    }
    return len;
}

static void check_txt(const gb_mdns_advertisement *adv,
                      const char *const *entries, size_t count)
{
    uint8_t expected[512];
    size_t expected_len = build_txt(expected, sizeof(expected), entries, count);
    CHECK(expected_len > 0);
    CHECK_INT_EQ(adv->txt_len, expected_len);
    if (expected_len > 0 && adv->txt_len == expected_len) {
        CHECK_BYTES_EQ(adv->txt, expected, expected_len);
    }
}

/* ------------------------------------------------------------------ */
/* DNS query builder + response parser                                 */
/* ------------------------------------------------------------------ */

static size_t build_query(uint8_t *out, size_t cap, uint16_t id,
                          uint16_t flags, const char *name, uint16_t qtype,
                          uint16_t qclass)
{
    if (cap < 12u) return 0;
    memset(out, 0, 12u);
    out[0] = (uint8_t)(id >> 8);
    out[1] = (uint8_t)(id & 0xFFu);
    out[2] = (uint8_t)(flags >> 8);
    out[3] = (uint8_t)(flags & 0xFFu);
    out[5] = 1; /* QDCOUNT = 1 */
    size_t len = 12u;
    const char *p = name;
    while (*p) {
        const char *dot = strchr(p, '.');
        size_t label = dot ? (size_t)(dot - p) : strlen(p);
        if (label == 0 || label > 63u || len + 1u + label + 5u > cap) return 0;
        out[len++] = (uint8_t)label;
        memcpy(out + len, p, label);
        len += label;
        if (!dot) break;
        p = dot + 1;
    }
    out[len++] = 0;
    out[len++] = (uint8_t)(qtype >> 8);
    out[len++] = (uint8_t)(qtype & 0xFFu);
    out[len++] = (uint8_t)(qclass >> 8);
    out[len++] = (uint8_t)(qclass & 0xFFu);
    return len;
}

typedef struct parsed_rr {
    char name[128];
    uint16_t type;
    uint16_t rr_class;
    uint32_t ttl;
    uint16_t rdlength;
    size_t rdata_offset;
} parsed_rr;

typedef struct parsed_message {
    uint16_t id;
    uint16_t flags;
    uint16_t qdcount;
    uint16_t ancount;
    uint16_t nscount;
    uint16_t arcount;
    parsed_rr answers[8];
    size_t answer_count;
    parsed_rr additional[8];
    size_t additional_count;
    const uint8_t *data;
    size_t len;
} parsed_message;

static uint16_t read_u16(const uint8_t *data, size_t offset)
{
    return (uint16_t)(((uint16_t)data[offset] << 8) | data[offset + 1u]);
}

static uint32_t read_u32(const uint8_t *data, size_t offset)
{
    return ((uint32_t)data[offset] << 24) |
           ((uint32_t)data[offset + 1u] << 16) |
           ((uint32_t)data[offset + 2u] << 8) |
           (uint32_t)data[offset + 3u];
}

static bool read_name(const uint8_t *data, size_t len, size_t *offset,
                      char *out, size_t out_cap)
{
    size_t pos = *offset;
    size_t out_len = 0;
    if (out && out_cap > 0) out[0] = '\0';
    while (pos < len) {
        uint8_t label = data[pos];
        if ((label & 0xC0u) != 0) return false; /* encoder never compresses */
        pos++;
        if (label == 0) {
            if (out && out_cap > 0) out[out_len] = '\0';
            *offset = pos;
            return true;
        }
        if (pos + label > len) return false;
        if (out && out_cap > 0) {
            size_t need = (out_len > 0 ? 1u : 0u) + label;
            if (out_len + need + 1u > out_cap) return false;
            if (out_len > 0) out[out_len++] = '.';
            memcpy(out + out_len, data + pos, label);
            out_len += label;
        }
        pos += label;
    }
    return false;
}

static bool parse_record(const uint8_t *data, size_t len, size_t *offset,
                         parsed_rr *rr)
{
    memset(rr, 0, sizeof(*rr));
    if (!read_name(data, len, offset, rr->name, sizeof(rr->name))) return false;
    if (*offset + 10u > len) return false;
    rr->type = read_u16(data, *offset);
    rr->rr_class = read_u16(data, *offset + 2u);
    rr->ttl = read_u32(data, *offset + 4u);
    rr->rdlength = read_u16(data, *offset + 8u);
    *offset += 10u;
    if (*offset + rr->rdlength > len) return false;
    rr->rdata_offset = *offset;
    *offset += rr->rdlength;
    return true;
}

static bool parse_message(const uint8_t *data, size_t len, parsed_message *msg)
{
    memset(msg, 0, sizeof(*msg));
    msg->data = data;
    msg->len = len;
    if (len < 12u) return false;
    msg->id = read_u16(data, 0);
    msg->flags = read_u16(data, 2);
    msg->qdcount = read_u16(data, 4);
    msg->ancount = read_u16(data, 6);
    msg->nscount = read_u16(data, 8);
    msg->arcount = read_u16(data, 10);
    size_t offset = 12u;
    for (uint16_t i = 0; i < msg->qdcount; i++) {
        if (!read_name(data, len, &offset, NULL, 0)) return false;
        if (offset + 4u > len) return false;
        offset += 4u;
    }
    size_t total = (size_t)msg->ancount + (size_t)msg->nscount +
                   (size_t)msg->arcount;
    for (size_t i = 0; i < total; i++) {
        parsed_rr rr;
        if (!parse_record(data, len, &offset, &rr)) return false;
        if (i < (size_t)msg->ancount) {
            if (msg->answer_count < 8u) msg->answers[msg->answer_count++] = rr;
        } else if (i >= (size_t)msg->ancount + (size_t)msg->nscount) {
            if (msg->additional_count < 8u)
                msg->additional[msg->additional_count++] = rr;
        }
    }
    return offset == len;
}

static const parsed_rr *find_rr(const parsed_rr *records, size_t count,
                                uint16_t type)
{
    for (size_t i = 0; i < count; i++) {
        if (records[i].type == type) return &records[i];
    }
    return NULL;
}

static void check_rdata_name(const parsed_message *msg, const parsed_rr *rr,
                             const char *expected)
{
    char name[128];
    size_t offset = rr->rdata_offset;
    bool ok = read_name(msg->data, msg->len, &offset, name, sizeof(name)) &&
              offset == rr->rdata_offset + (size_t)rr->rdlength;
    CHECK(ok);
    if (ok) CHECK_STR_EQ(name, expected);
}

static size_t encode_query_response(const gb_mdns_advertisement *adv,
                                    const char *name, uint16_t qtype,
                                    uint16_t qclass, uint8_t *out, size_t cap)
{
    uint8_t query[512];
    size_t query_len = build_query(query, sizeof(query), 0x1234u, 0u, name,
                                   qtype, qclass);
    if (query_len == 0) return 0;
    return gb_mdns_encode_response(adv, query, query_len, out, cap);
}

/* ------------------------------------------------------------------ */
/* Tests                                                              */
/* ------------------------------------------------------------------ */

static GbProduct *g_product;

static gb_server *new_server(void)
{
    return create_server(&g_config, g_product);
}

static void test_txt_unassociated(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_UNASSOCIATED);
    CHECK_STR_EQ(adv.service_type, GB_MDNS_SERVICE_UNASSOCIATED);
    CHECK_STR_EQ(adv.instance_name, TEST_DID_HEX);
    CHECK_STR_EQ(adv.host_name, TEST_HOST_NAME);
    CHECK_INT_EQ(adv.port, 0x1234);
    CHECK_BYTES_EQ(adv.ipv4, k_test_ipv4, 4);
    static const char *const entries[] = {
        "Version=1",
        ("DeviceID=" TEST_DID_HEX),
        "BrandID=7",
        "CategoryID=15",
        "DescriptionCode=003",
        "Capability=1564",
        "ProductInfoQueryID=P1000",
        "ExtendData=EXT123456"
    };
    check_txt(&adv, entries, sizeof(entries) / sizeof(entries[0]));
    gb_server_destroy(server);
}

static void test_txt_associated(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_acl_record record;
    memset(&record, 0, sizeof(record));
    CHECK(gb_server_set_acl(server, &record, 1));
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_ASSOCIATED);
    CHECK_STR_EQ(adv.service_type, GB_MDNS_SERVICE_ASSOCIATED);
    CHECK_STR_EQ(adv.instance_name, TEST_DID_HEX);
    CHECK_STR_EQ(adv.host_name, TEST_HOST_NAME);
    static const char *const entries[] = {
        "Version=1",
        "Capability=3",
        "ProductInfoQueryID=P1000",
        "ModelID=abcd01",
        "HeartbeatPeriod=30"
    };
    check_txt(&adv, entries, sizeof(entries) / sizeof(entries[0]));
    gb_server_destroy(server);
}

static void test_state_transitions(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_UNASSOCIATED);

    gb_server_close_association_window(server);
    CHECK(!gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_NONE);

    gb_server_open_association_window(server, 0u, 600u);
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_UNASSOCIATED);

    gb_acl_record record;
    memset(&record, 0, sizeof(record));
    CHECK(gb_server_set_acl(server, &record, 1));
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_ASSOCIATED);

    gb_server_factory_reset(server, 0u, false);
    CHECK(!gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_NONE);

    gb_server_factory_reset(server, 0u, true);
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    CHECK_INT_EQ(adv.kind, GB_MDNS_KIND_UNASSOCIATED);
    gb_server_destroy(server);
}

static void test_extend_data(void)
{
    gb_server_config config = g_config;
    config.extend_data[0] = '\0';
    gb_server *plain = create_server(&config, g_product);
    CHECK(plain != NULL);
    if (plain) {
        gb_mdns_advertisement adv;
        CHECK(gb_mdns_advertisement_from_server(plain, 0x1234u, k_test_ipv4, &adv));
        static const char *const entries[] = {
            "Version=1",
            ("DeviceID=" TEST_DID_HEX),
            "BrandID=7",
            "CategoryID=15",
            "DescriptionCode=003",
            "Capability=1564",
            "ProductInfoQueryID=P1000"
        };
        check_txt(&adv, entries, sizeof(entries) / sizeof(entries[0]));
        gb_server_destroy(plain);
    }

    config = g_config;
    memset(config.extend_data, 0, sizeof(config.extend_data));
    memset(config.extend_data, 'E', 100);
    gb_server *long_ext = create_server(&config, g_product);
    CHECK(long_ext != NULL);
    if (long_ext) {
        gb_mdns_advertisement adv;
        CHECK(gb_mdns_advertisement_from_server(long_ext, 0x1234u, k_test_ipv4, &adv));
        char extend_entry[128];
        snprintf(extend_entry, sizeof(extend_entry), "ExtendData=%.64s",
                 config.extend_data);
        const char *entries[] = {
            "Version=1",
            ("DeviceID=" TEST_DID_HEX),
            "BrandID=7",
            "CategoryID=15",
            "DescriptionCode=003",
            "Capability=1564",
            "ProductInfoQueryID=P1000",
            extend_entry
        };
        check_txt(&adv, entries, sizeof(entries) / sizeof(entries[0]));
        gb_server_destroy(long_ext);
    }
}

static void test_query_ptr(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));

    uint8_t response[768];
    size_t len = encode_query_response(&adv, TEST_SERVICE_ISP, DNS_PTR, 1u,
                                       response, sizeof(response));
    CHECK(len > 0);
    parsed_message msg;
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.id, 0);
        CHECK_INT_EQ(msg.flags, 0x8400);
        CHECK_INT_EQ(msg.qdcount, 0);
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK_INT_EQ(msg.nscount, 0);
        CHECK_INT_EQ(msg.arcount, 3);
        CHECK_INT_EQ(msg.answer_count, 1);
        CHECK_INT_EQ(msg.additional_count, 3);
        if (msg.answer_count >= 1) {
            const parsed_rr *ptr = &msg.answers[0];
            CHECK_STR_EQ(ptr->name, TEST_SERVICE_ISP);
            CHECK_INT_EQ(ptr->type, DNS_PTR);
            CHECK_INT_EQ(ptr->rr_class, 1);
            CHECK_INT_EQ(ptr->ttl, GB_MDNS_TTL_SEC);
            check_rdata_name(&msg, ptr, TEST_INSTANCE_ISP);
        }
        const parsed_rr *srv = find_rr(msg.additional, msg.additional_count,
                                       DNS_SRV);
        CHECK(srv != NULL);
        if (srv) {
            CHECK_STR_EQ(srv->name, TEST_INSTANCE_ISP);
            CHECK_INT_EQ(srv->rr_class, 0x8001);
            CHECK_INT_EQ(srv->ttl, GB_MDNS_TTL_SEC);
            CHECK_INT_EQ(srv->rdlength, 6 + 1 + 12 + 1 + 5 + 1);
            CHECK_INT_EQ(read_u16(msg.data, srv->rdata_offset), 0);
            CHECK_INT_EQ(read_u16(msg.data, srv->rdata_offset + 2u), 0);
            CHECK_INT_EQ(read_u16(msg.data, srv->rdata_offset + 4u), 0x1234);
            size_t target_off = srv->rdata_offset + 6u;
            char target[64];
            CHECK(read_name(msg.data, msg.len, &target_off, target,
                            sizeof(target)));
            CHECK_STR_EQ(target, TEST_HOST_NAME);
            CHECK_INT_EQ(target_off - srv->rdata_offset, srv->rdlength);
        }
        const parsed_rr *txt = find_rr(msg.additional, msg.additional_count,
                                       DNS_TXT);
        CHECK(txt != NULL);
        if (txt) {
            CHECK_STR_EQ(txt->name, TEST_INSTANCE_ISP);
            CHECK_INT_EQ(txt->rr_class, 0x8001);
            CHECK_INT_EQ(txt->ttl, GB_MDNS_TTL_SEC);
            CHECK_INT_EQ(txt->rdlength, adv.txt_len);
            if (txt->rdlength == adv.txt_len && adv.txt_len > 0)
                CHECK_BYTES_EQ(msg.data + txt->rdata_offset, adv.txt, adv.txt_len);
        }
        const parsed_rr *a = find_rr(msg.additional, msg.additional_count,
                                     DNS_A);
        CHECK(a != NULL);
        if (a) {
            CHECK_STR_EQ(a->name, TEST_HOST_NAME);
            CHECK_INT_EQ(a->rr_class, 0x8001);
            CHECK_INT_EQ(a->ttl, GB_MDNS_TTL_SEC);
            CHECK_INT_EQ(a->rdlength, 4);
            CHECK_BYTES_EQ(msg.data + a->rdata_offset, k_test_ipv4, 4);
        }
    }
    gb_server_destroy(server);
}

static void test_query_types(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    uint8_t response[768];
    parsed_message msg;

    /* SRV on the instance name -> SRV answer + A additional. */
    size_t len = encode_query_response(&adv, TEST_INSTANCE_ISP, DNS_SRV, 1u,
                                       response, sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK_INT_EQ(msg.arcount, 1);
        CHECK(msg.answer_count >= 1 && msg.answers[0].type == DNS_SRV);
        CHECK(find_rr(msg.additional, msg.additional_count, DNS_A) != NULL);
    }

    /* TXT on the instance name -> TXT answer + A additional. */
    len = encode_query_response(&adv, TEST_INSTANCE_ISP, DNS_TXT, 1u,
                                response, sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK_INT_EQ(msg.arcount, 1);
        CHECK(msg.answer_count >= 1 && msg.answers[0].type == DNS_TXT);
        if (msg.answer_count >= 1) CHECK_INT_EQ(msg.answers[0].rdlength, adv.txt_len);
    }

    /* A on the host name -> single A answer, no additional records. */
    len = encode_query_response(&adv, TEST_HOST_NAME, DNS_A, 1u,
                                response, sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK_INT_EQ(msg.arcount, 0);
        CHECK(msg.answer_count >= 1 && msg.answers[0].type == DNS_A);
        if (msg.answer_count >= 1)
            CHECK_BYTES_EQ(msg.data + msg.answers[0].rdata_offset, k_test_ipv4, 4);
    }

    /* ANY on the instance name -> SRV and TXT answers + A additional. */
    len = encode_query_response(&adv, TEST_INSTANCE_ISP, DNS_ANY, 1u,
                                response, sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 2);
        CHECK_INT_EQ(msg.arcount, 1);
        CHECK(find_rr(msg.answers, msg.answer_count, DNS_SRV) != NULL);
        CHECK(find_rr(msg.answers, msg.answer_count, DNS_TXT) != NULL);
    }

    /* The QU bit in the question class is ignored. */
    len = encode_query_response(&adv, TEST_SERVICE_ISP, DNS_PTR, 0x8001u,
                                response, sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK(find_rr(msg.answers, msg.answer_count, DNS_PTR) != NULL);
    }

    /* Names are compared case-insensitively. */
    len = encode_query_response(&adv, "_ISP._UDP.LOCAL", DNS_PTR, 1u,
                                response, sizeof(response));
    CHECK(len > 0);

    /* DNS-SD service enumeration meta query. */
    len = encode_query_response(&adv, TEST_META, DNS_PTR, 1u,
                                response, sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK(msg.answer_count >= 1 && msg.answers[0].type == DNS_PTR);
        if (msg.answer_count >= 1) {
            CHECK_STR_EQ(msg.answers[0].name, TEST_META);
            check_rdata_name(&msg, &msg.answers[0], TEST_SERVICE_ISP);
        }
    }

    /* Queries for other services or unrelated names are ignored. */
    CHECK_INT_EQ(encode_query_response(&adv, TEST_SERVICE_ISO, DNS_PTR, 1u,
                                       response, sizeof(response)), 0);
    CHECK_INT_EQ(encode_query_response(&adv, "_other._udp.local", DNS_PTR, 1u,
                                       response, sizeof(response)), 0);
    CHECK_INT_EQ(encode_query_response(&adv, TEST_HOST_NAME, DNS_TXT, 1u,
                                       response, sizeof(response)), 0);
    CHECK_INT_EQ(encode_query_response(&adv, TEST_SERVICE_ISP, DNS_PTR, 3u,
                                       response, sizeof(response)), 0);
    gb_server_destroy(server);
}

static void test_no_a_record(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    static const uint8_t zero_ip[4] = { 0, 0, 0, 0 };
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, zero_ip, &adv));
    uint8_t packet[768];
    parsed_message msg;
    size_t len = gb_mdns_encode_announcement(&adv, packet, sizeof(packet));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(packet, len, &msg));
        CHECK_INT_EQ(msg.ancount, 3);
        CHECK_INT_EQ(msg.arcount, 0);
        CHECK(find_rr(msg.answers, msg.answer_count, DNS_A) == NULL);
    }
    len = encode_query_response(&adv, TEST_SERVICE_ISP, DNS_PTR, 1u,
                                packet, sizeof(packet));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(packet, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1);
        CHECK_INT_EQ(msg.arcount, 2);
        CHECK(find_rr(msg.additional, msg.additional_count, DNS_A) == NULL);
    }
    gb_server_destroy(server);
}

static void test_announcement_goodbye(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    uint8_t packet[768];
    parsed_message msg;

    size_t len = gb_mdns_encode_announcement(&adv, packet, sizeof(packet));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(packet, len, &msg));
        CHECK_INT_EQ(msg.id, 0);
        CHECK_INT_EQ(msg.flags, 0x8400);
        CHECK_INT_EQ(msg.qdcount, 0);
        CHECK_INT_EQ(msg.ancount, 4);
        CHECK_INT_EQ(msg.nscount, 0);
        CHECK_INT_EQ(msg.arcount, 0);
        CHECK_INT_EQ(msg.answer_count, 4);
        if (msg.answer_count == 4) {
            CHECK_STR_EQ(msg.answers[0].name, TEST_SERVICE_ISP);
            CHECK_INT_EQ(msg.answers[0].type, DNS_PTR);
            CHECK_INT_EQ(msg.answers[0].rr_class, 1);
            check_rdata_name(&msg, &msg.answers[0], TEST_INSTANCE_ISP);
            CHECK_STR_EQ(msg.answers[1].name, TEST_INSTANCE_ISP);
            CHECK_INT_EQ(msg.answers[1].type, DNS_SRV);
            CHECK_INT_EQ(msg.answers[1].rr_class, 0x8001);
            CHECK_STR_EQ(msg.answers[2].name, TEST_INSTANCE_ISP);
            CHECK_INT_EQ(msg.answers[2].type, DNS_TXT);
            CHECK_INT_EQ(msg.answers[2].rr_class, 0x8001);
            CHECK_STR_EQ(msg.answers[3].name, TEST_HOST_NAME);
            CHECK_INT_EQ(msg.answers[3].type, DNS_A);
            CHECK_INT_EQ(msg.answers[3].rr_class, 0x8001);
            for (size_t i = 0; i < 4; i++)
                CHECK_INT_EQ(msg.answers[i].ttl, GB_MDNS_TTL_SEC);
        }
    }

    len = gb_mdns_encode_goodbye(&adv, packet, sizeof(packet));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(packet, len, &msg));
        CHECK_INT_EQ(msg.flags, 0x8400);
        CHECK_INT_EQ(msg.ancount, 4);
        for (size_t i = 0; i < msg.answer_count; i++)
            CHECK_INT_EQ(msg.answers[i].ttl, 0);
    }
    gb_server_destroy(server);
}

static void test_compression_and_malformed(void)
{
    gb_server *server = new_server();
    CHECK(server != NULL);
    if (!server) return;
    gb_mdns_advertisement adv;
    CHECK(gb_mdns_advertisement_from_server(server, 0x1234u, k_test_ipv4, &adv));
    uint8_t response[768];
    parsed_message msg;

    /* Two questions; the second reuses the first name through a pointer. */
    uint8_t query[512];
    memset(query, 0, sizeof(query));
    query[5] = 2; /* QDCOUNT */
    size_t offset = 12;
    const char *name = TEST_SERVICE_ISP;
    const char *p = name;
    while (*p) {
        const char *dot = strchr(p, '.');
        size_t label = dot ? (size_t)(dot - p) : strlen(p);
        query[offset++] = (uint8_t)label;
        memcpy(query + offset, p, label);
        offset += label;
        if (!dot) break;
        p = dot + 1;
    }
    query[offset++] = 0;
    query[offset++] = 0;
    query[offset++] = DNS_PTR;
    query[offset++] = 0;
    query[offset++] = 1;
    query[offset++] = 0xC0;
    query[offset++] = 0x0C; /* pointer to offset 12 */
    query[offset++] = 0;
    query[offset++] = DNS_PTR;
    query[offset++] = 0;
    query[offset++] = 1;
    size_t len = gb_mdns_encode_response(&adv, query, offset, response,
                                         sizeof(response));
    CHECK(len > 0);
    if (len > 0) {
        CHECK(parse_message(response, len, &msg));
        CHECK_INT_EQ(msg.ancount, 1); /* deduplicated */
        CHECK_INT_EQ(msg.arcount, 3);
    }

    /* Pointer loop: the parser must stop without hanging. */
    memset(query, 0, sizeof(query));
    query[5] = 1;
    offset = 12;
    query[offset++] = 0xC0;
    query[offset++] = 0x0C;
    query[offset++] = 0;
    query[offset++] = DNS_PTR;
    query[offset++] = 0;
    query[offset++] = 1;
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, query, offset, response,
                                         sizeof(response)), 0);

    /* Truncated / malformed packets. */
    uint8_t valid[512];
    size_t valid_len = build_query(valid, sizeof(valid), 1u, 0u,
                                   TEST_SERVICE_ISP, DNS_PTR, 1u);
    CHECK(valid_len > 12);
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, valid, 5, response,
                                         sizeof(response)), 0);
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, valid, 12, response,
                                         sizeof(response)), 0);
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, valid, valid_len - 1,
                                         response, sizeof(response)), 0);
    /* A response packet is never answered. */
    uint8_t other[512];
    size_t response_query_len = build_query(other, sizeof(other), 1u, 0x8400u,
                                            TEST_SERVICE_ISP, DNS_PTR, 1u);
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, other, response_query_len,
                                         response, sizeof(response)), 0);
    /* Non-QUERY opcode. */
    size_t update_len = build_query(other, sizeof(other), 1u, 0x2800u,
                                    TEST_SERVICE_ISP, DNS_PTR, 1u);
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, other, update_len, response,
                                         sizeof(response)), 0);
    /* Invalid label length past the end of the packet. */
    uint8_t bad_name[32];
    memset(bad_name, 0, sizeof(bad_name));
    bad_name[5] = 1;
    bad_name[12] = 40;
    bad_name[13] = 'a';
    bad_name[14] = 0;
    bad_name[16] = DNS_PTR;
    bad_name[18] = 1;
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, bad_name, 19, response,
                                         sizeof(response)), 0);
    /* Reserved label type (0x40). */
    memset(bad_name, 0, sizeof(bad_name));
    bad_name[5] = 1;
    bad_name[12] = 0x40;
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, bad_name, 13, response,
                                         sizeof(response)), 0);

    /* Output capacity checks. */
    uint8_t small[768];
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, valid, valid_len, small, 20), 0);
    CHECK_INT_EQ(gb_mdns_encode_response(&adv, valid, valid_len, small, 0), 0);
    CHECK_INT_EQ(gb_mdns_encode_announcement(&adv, small, 20), 0);
    CHECK_INT_EQ(gb_mdns_encode_goodbye(&adv, small, 20), 0);
    CHECK_INT_EQ(gb_mdns_encode_announcement(&adv, small, 0), 0);
    CHECK_INT_EQ(gb_mdns_encode_announcement(NULL, small, sizeof(small)), 0);
    CHECK_INT_EQ(gb_mdns_encode_response(NULL, valid, valid_len, response,
                                         sizeof(response)), 0);

    /* Every prefix of a valid query is handled without reading past it. */
    for (size_t prefix = 0; prefix < valid_len; prefix++) {
        size_t r = gb_mdns_encode_response(&adv, valid, prefix, response,
                                           sizeof(response));
        CHECK(r <= sizeof(response));
    }

    /* Deterministic garbage must never overflow the output buffer. */
    uint32_t state = 0x12345678u;
    for (int round = 0; round < 200; round++) {
        uint8_t garbage[64];
        for (size_t i = 0; i < sizeof(garbage); i++) {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            garbage[i] = (uint8_t)(state & 0xFFu);
        }
        size_t r = gb_mdns_encode_response(&adv, garbage, sizeof(garbage),
                                           response, sizeof(response));
        CHECK(r <= sizeof(response));
    }
    gb_server_destroy(server);
}

int main(void)
{
    g_product = make_test_product();
    CHECK(g_product != NULL);
    if (!g_product) return test_summary("test_mdns");
    g_config = make_config();
    TEST_RUN(test_txt_unassociated);
    TEST_RUN(test_txt_associated);
    TEST_RUN(test_state_transitions);
    TEST_RUN(test_extend_data);
    TEST_RUN(test_query_ptr);
    TEST_RUN(test_query_types);
    TEST_RUN(test_no_a_record);
    TEST_RUN(test_announcement_goodbye);
    TEST_RUN(test_compression_and_malformed);
    GbProduct_Delete(g_product);
    return test_summary("test_mdns");
}
