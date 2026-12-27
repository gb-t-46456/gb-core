#include "test_util.h"

#include "gbcore/stack/codec/gb_codec.h"
#include "gbcore/stack/crypto/gb_crypto.h"
#include <gbcore/model/gb_model.h>
#include "gbcore/stack/platform/gb_platform.h"
#include "gbcore/stack/qr/gb_qr.h"
#include "gbcore/stack/server/gb_server.h"
#include "gbcore/stack/transport/gb_session.h"
#include "gbcore/stack/transport/gb_transport.h"

#include "gb_crypto_internal.h"
#include "gb_runtime.h"

#include <stdlib.h>

#define TEST_QUEUE_CAP 512
#define TEST_BUF_SIZE 16384

#define TEST_UTC_PROVISION 1700000000u
#define TEST_UTC_SESSION 1700000010u
#define TEST_UTC_SESSION_2 1700000020u
#define TEST_FUTURE_TIME 2000000000u

/* ------------------------------------------------------------------ */
/* Test model                                                          */
/* ------------------------------------------------------------------ */

#define URN_POWER "urn:gb-t-46456:property:power:0000006e:gb:test-device:1"
#define URN_BRIGHTNESS "urn:gb-t-46456:property:brightness:0000006f:gb:test-device:1"
#define URN_MODE "urn:gb-t-46456:property:mode:00000070:gb:test-device:1"
#define URN_NAME "urn:gb-t-46456:property:name:00000071:gb:test-device:1"
#define URN_CONTROL "urn:gb-t-46456:property:control:00000072:gb:test-device:1"
#define URN_ERRORS "urn:gb-t-46456:property:errors:00000073:gb:test-device:1"

static const char k_test_device_description[] =
    "GB test device padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-padding-";

static GbProperty *make_property(uint16_t iid, const char *slug, uint32_t uuid,
                                 GbFormat format, GbAccess access,
                                 const char *description, const char *type_urn,
                                 const char *unit, int max_length)
{
    GbProperty *property = GbProperty_NewInstance(
        iid, "gb-t-46456", slug, uuid, "test-device", format, access, unit);
    if (!property) return NULL;
    GbProperty_SetTypeUrn(property, type_urn);
    GbProperty_SetDescription(property, description);
    if (max_length > 0) property->maxLength = (uint16_t)max_length;
    return property;
}

static bool property_set_range(GbProperty *property, int32_t min, int32_t max,
                               int32_t step)
{
    GbJsonValue *vmin = GbJsonValue_NewInteger(min);
    GbJsonValue *vmax = GbJsonValue_NewInteger(max);
    GbJsonValue *vstep = GbJsonValue_NewInteger(step);
    if (!vmin || !vmax || !vstep) {
        if (vmin) GbJsonValue_Delete(vmin);
        if (vmax) GbJsonValue_Delete(vmax);
        if (vstep) GbJsonValue_Delete(vstep);
        return false;
    }
    property->valueRange = GbValueRange_New(vmin, vmax, vstep);
    GbJsonValue_Delete(vmin);
    GbJsonValue_Delete(vmax);
    GbJsonValue_Delete(vstep);
    return property->valueRange != NULL;
}

static bool property_add_list_entry(GbProperty *property, GbJsonValue *value,
                                    const char *description, bool is_bit,
                                    uint32_t bit)
{
    if (!value) return false;
    if (!property->valueList) {
        property->valueList = GbValueList_New();
        if (!property->valueList) {
            GbJsonValue_Delete(value);
            return false;
        }
    }
    GbRet ret = GbValueList_PutEx(property->valueList, value, description,
                                  is_bit, bit);
    GbJsonValue_Delete(value);
    return ret == GB_BASE_RET_OK;
}

static bool add_property(GbService *service, GbProperty *property)
{
    if (!property) return false;
    if (GbList_AddTail(&service->properties, property) == NULL) {
        GbProperty_Delete(property);
        return false;
    }
    return true;
}

static bool add_action(GbService *service, GbAction *action)
{
    if (!action) return false;
    if (GbList_AddTail(&service->actions, action) == NULL) {
        GbAction_Delete(action);
        return false;
    }
    return true;
}

static bool add_event(GbService *service, GbEvent *event)
{
    if (!event) return false;
    if (GbList_AddTail(&service->events, event) == NULL) {
        GbEvent_Delete(event);
        return false;
    }
    return true;
}

static bool add_service(GbProduct *product, GbService *service)
{
    if (!service) return false;
    if (GbList_AddTail(&product->device.services, service) == NULL) {
        GbService_Delete(service);
        return false;
    }
    return true;
}

static GbProduct *make_test_product(void)
{
    GbProduct *product = GbProduct_New();
    if (!product) return NULL;
    GbProduct_SetTypeUrn(product,
        "urn:gb-t-46456:device:test-device:00000000:gb:test-device:1");
    GbProduct_SetDescription(product, k_test_device_description);

    GbService *s2 = GbService_NewInstance(2, "gb-t-46456", "dimmer-light",
                                          0x6b, "test-device");
    if (!s2) goto fail;
    GbService_SetTypeUrn(s2,
        "urn:gb-t-46456:service:dimmer-light:0000006b:gb:test-device:1");
    GbService_SetDescription(s2, "Dimmer light");
    if (!add_service(product, s2)) goto fail;

    GbProperty *power = make_property(
        1, "power", 0x6e, GB_MODEL_FORMAT_BOOL,
        GB_ACCESS_READ | GB_ACCESS_WRITE | GB_ACCESS_NOTIFY,
        "Power", URN_POWER, NULL, -1);
    if (!add_property(s2, power)) goto fail;
    if (!property_add_list_entry(power, GbJsonValue_NewBoolean(false), "Off", false, 0) ||
        !property_add_list_entry(power, GbJsonValue_NewBoolean(true), "On", false, 0))
        goto fail;

    GbProperty *brightness = make_property(
        2, "brightness", 0x6f, GB_MODEL_FORMAT_UINT8,
        GB_ACCESS_READ | GB_ACCESS_WRITE | GB_ACCESS_NOTIFY,
        "Brightness", URN_BRIGHTNESS, "%", -1);
    if (!add_property(s2, brightness)) goto fail;
    if (!property_set_range(brightness, 0, 100, 2)) goto fail;

    GbProperty *mode = make_property(
        3, "mode", 0x70, GB_MODEL_FORMAT_UINT8, GB_ACCESS_READ,
        "Mode", URN_MODE, NULL, -1);
    if (!add_property(s2, mode)) goto fail;
    if (!property_set_range(mode, 0, 3, 1)) goto fail;

    GbProperty *name = make_property(
        4, "name", 0x71, GB_MODEL_FORMAT_STRING,
        GB_ACCESS_READ | GB_ACCESS_WRITE, "Name", URN_NAME, NULL, 16);
    if (!add_property(s2, name)) goto fail;

    GbProperty *control = make_property(
        5, "control", 0x72, GB_MODEL_FORMAT_UINT8, GB_ACCESS_WRITE,
        "Control", URN_CONTROL, NULL, -1);
    if (!add_property(s2, control)) goto fail;

    GbAction *toggle = GbAction_NewInstance(1, "gb-t-46456", "toggle", 0x68,
                                            "test-device");
    if (!toggle) goto fail;
    GbAction_SetTypeUrn(toggle,
        "urn:gb-t-46456:action:toggle:00000068:gb:test-device:1");
    GbAction_SetDescription(toggle, "Toggle");
    if (!add_action(s2, toggle)) goto fail;

    GbAction *set_brightness = GbAction_NewInstance(
        2, "gb-t-46456", "set-brightness", 0x69, "test-device");
    if (!set_brightness) goto fail;
    GbAction_SetTypeUrn(set_brightness,
        "urn:gb-t-46456:action:set-brightness:00000069:gb:test-device:1");
    GbAction_SetDescription(set_brightness, "Set brightness");
    if (!add_action(s2, set_brightness)) goto fail;
    if (GB_RET_FAILED(GbAction_InAdd(set_brightness, 2)) ||
        GB_RET_FAILED(GbAction_OutAdd(set_brightness, 2)))
        goto fail;

    GbEvent *changed = GbEvent_NewInstance(
        1, "gb-t-46456", "brightness-changed", 0x6a, "test-device");
    if (!changed) goto fail;
    GbEvent_SetTypeUrn(changed,
        "urn:gb-t-46456:event:brightness-changed:0000006a:gb:test-device:1");
    GbEvent_SetDescription(changed, "Brightness changed");
    if (!add_event(s2, changed)) goto fail;
    if (GB_RET_FAILED(GbEvent_ArgumentAdd(changed, 2))) goto fail;

    GbService *s3 = GbService_NewInstance(3, "gb-t-46456", "fault",
                                          0x6c, "test-device");
    if (!s3) goto fail;
    GbService_SetTypeUrn(s3,
        "urn:gb-t-46456:service:fault:0000006c:gb:test-device:1");
    GbService_SetDescription(s3, "Fault");
    if (!add_service(product, s3)) goto fail;

    GbProperty *errors = make_property(
        1, "errors", 0x73, GB_MODEL_FORMAT_BITMASK16,
        GB_ACCESS_READ | GB_ACCESS_NOTIFY, "Errors", URN_ERRORS, NULL, -1);
    if (!add_property(s3, errors)) goto fail;
    if (!property_add_list_entry(errors, GbJsonValue_NewInteger(0), "Overflow", true, 0) ||
        !property_add_list_entry(errors, GbJsonValue_NewInteger(1), "Overheat", true, 1))
        goto fail;

    return product;

fail:
    GbProduct_Delete(product);
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Loopback harness                                                    */
/* ------------------------------------------------------------------ */

typedef struct byte_queue {
    uint8_t *data[TEST_QUEUE_CAP];
    size_t len[TEST_QUEUE_CAP];
    size_t head;
    size_t count;
} byte_queue;

static void queue_clear(byte_queue *q)
{
    while (q->count > 0) {
        free(q->data[q->head]);
        q->data[q->head] = NULL;
        q->len[q->head] = 0;
        q->head = (q->head + 1) % TEST_QUEUE_CAP;
        q->count--;
    }
}

static bool queue_push(byte_queue *q, const uint8_t *data, size_t len)
{
    if (q->count >= TEST_QUEUE_CAP) return false;
    uint8_t *copy = (uint8_t *)malloc(len > 0 ? len : 1);
    if (!copy) return false;
    if (len > 0) memcpy(copy, data, len);
    size_t index = (q->head + q->count) % TEST_QUEUE_CAP;
    q->data[index] = copy;
    q->len[index] = len;
    q->count++;
    return true;
}

static uint8_t *queue_pop(byte_queue *q, size_t *len)
{
    if (q->count == 0) return NULL;
    size_t index = q->head;
    uint8_t *data = q->data[index];
    *len = q->len[index];
    q->data[index] = NULL;
    q->len[index] = 0;
    q->head = (q->head + 1) % TEST_QUEUE_CAP;
    q->count--;
    return data;
}

typedef struct harness {
    gb_server *server;
    gb_peer peer;
    gb_reliable_transport transport;
    gb_reliable_config transport_config;
    byte_queue to_server;
    byte_queue to_client;
    byte_queue incoming;
    gb_session_cipher cipher;
    bool has_cipher;
    uint32_t tx_msg_id;
    uint32_t last_rx_msg_id;
    int sync_events;
    bool ble;
    uint16_t ble_handle;
    uint16_t ble_att_mtu;
    gb_peer last_send_peer;
    bool has_send_peer;
} harness;

static void harness_client_send_raw(void *user, const uint8_t *data, size_t len)
{
    harness *h = (harness *)user;
    queue_push(&h->to_server, data, len);
}

static void harness_client_on_message(void *user, const uint8_t *data, size_t len)
{
    harness *h = (harness *)user;
    queue_push(&h->incoming, data, len);
}

static void harness_client_on_event(void *user, gb_transport_event_type event,
                                    uint8_t result_code, const char *detail)
{
    (void)result_code;
    (void)detail;
    harness *h = (harness *)user;
    if (event == GB_TRANSPORT_EVENT_SYNC_COMPLETED) h->sync_events++;
}

static void harness_server_send(void *user, const gb_peer *to,
                                const uint8_t *data, size_t len)
{
    harness *h = (harness *)user;
    h->last_send_peer = *to;
    h->has_send_peer = true;
    queue_push(&h->to_client, data, len);
}

static bool harness_init(harness *h, const GbProduct *product,
                         const gb_server_config *config,
                         const gb_reliable_config *transport_config)
{
    memset(h, 0, sizeof(*h));
    h->peer.is_ipv6 = false;
    h->peer.port = 46456;
    h->peer.address[0] = 192;
    h->peer.address[1] = 168;
    h->peer.address[2] = 1;
    h->peer.address[3] = 20;
    gb_reliable_config_default(&h->transport_config);
    if (transport_config) h->transport_config = *transport_config;
    if (!gb_reliable_init(&h->transport, &h->transport_config, h,
                          harness_client_send_raw, harness_client_on_message,
                          harness_client_on_event)) {
        return false;
    }
    h->server = gb_server_create(config, product, h, harness_server_send);
    if (!h->server) {
        gb_reliable_free(&h->transport);
        return false;
    }
    return true;
}

static void harness_free(harness *h)
{
    if (h->server) gb_server_destroy(h->server);
    h->server = NULL;
    gb_reliable_free(&h->transport);
    queue_clear(&h->to_server);
    queue_clear(&h->to_client);
    queue_clear(&h->incoming);
}

static bool harness_pump(harness *h, uint64_t now)
{
    for (int round = 0; round < 20000; round++) {
        if (h->to_server.count > 0) {
            size_t len = 0;
            uint8_t *wire = queue_pop(&h->to_server, &len);
            if (h->ble) {
                gb_server_handle_ble_frame(h->server, h->ble_handle, h->ble_att_mtu,
                                           wire, len);
            } else {
                gb_server_handle_datagram(h->server, &h->peer, wire, len);
            }
            free(wire);
            continue;
        }
        if (h->to_client.count > 0) {
            size_t len = 0;
            uint8_t *wire = queue_pop(&h->to_client, &len);
            gb_transport_frame frame;
            gb_transport_frame_init(&frame);
            if (gb_transport_frame_decode(wire, len, &frame)) {
                gb_reliable_receive(&h->transport, &frame, now);
                gb_transport_frame_free(&frame);
            }
            free(wire);
            continue;
        }
        return true;
    }
    return false;
}

static bool harness_sync(harness *h)
{
    uint64_t now = gb_platform_monotonic_ms();
    gb_reliable_initiate_sync(&h->transport, now);
    bool ok = harness_pump(h, now);
    return ok && h->transport.is_synced && h->sync_events >= 1;
}

static bool client_send_message(harness *h, const uint8_t *message, size_t len)
{
    uint64_t now = gb_platform_monotonic_ms();
    if (gb_reliable_send(&h->transport, message, len, now) != 0) return false;
    return harness_pump(h, now);
}

static bool client_send_plain(harness *h, uint8_t opcode,
                              const uint8_t *data, size_t len)
{
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = gb_buf_append_byte(&payload, opcode) &&
              (len == 0 || gb_buf_append(&payload, data, len));
    gb_buf wire;
    gb_buf_init(&wire);
    if (ok) ok = gb_session_encode_plain(0, NULL, NULL, payload.data, payload.len, &wire);
    gb_buf_free(&payload);
    if (ok) ok = client_send_message(h, wire.data, wire.len);
    gb_buf_free(&wire);
    return ok;
}

static bool client_pop_plain(harness *h, uint8_t *out, size_t cap, size_t *out_len)
{
    size_t len = 0;
    uint8_t *message = queue_pop(&h->incoming, &len);
    if (!message) return false;
    gb_session_plain_frame frame;
    gb_session_plain_frame_init(&frame);
    bool ok = gb_session_decode_plain(message, len, &frame);
    free(message);
    if (!ok) {
        gb_session_plain_frame_free(&frame);
        return false;
    }
    if (frame.payload.len > cap) {
        gb_session_plain_frame_free(&frame);
        return false;
    }
    if (frame.payload.len > 0) memcpy(out, frame.payload.data, frame.payload.len);
    *out_len = frame.payload.len;
    gb_session_plain_frame_free(&frame);
    return true;
}

static bool client_pop_encrypted(harness *h, uint8_t *out, size_t cap, size_t *out_len)
{
    if (!h->has_cipher) return false;
    size_t len = 0;
    uint8_t *message = queue_pop(&h->incoming, &len);
    if (!message) return false;
    gb_session_frame frame;
    gb_session_frame_init(&frame);
    gb_session_open_result result = gb_session_open(&h->cipher, message, len, &frame);
    free(message);
    if (result != GB_SESSION_OPEN_OK) {
        gb_session_frame_free(&frame);
        return false;
    }
    if (frame.msg_id <= h->last_rx_msg_id) {
        gb_session_frame_free(&frame);
        return false;
    }
    h->last_rx_msg_id = frame.msg_id;
    if (frame.payload.len > cap) {
        gb_session_frame_free(&frame);
        return false;
    }
    if (frame.payload.len > 0) memcpy(out, frame.payload.data, frame.payload.len);
    *out_len = frame.payload.len;
    gb_session_frame_free(&frame);
    return true;
}

static bool client_session_send(harness *h, uint8_t opcode,
                                const uint8_t *data, size_t len)
{
    if (!h->has_cipher) return false;
    gb_buf payload;
    gb_buf_init(&payload);
    bool ok = gb_buf_append_byte(&payload, opcode) &&
              (len == 0 || gb_buf_append(&payload, data, len));
    gb_buf wire;
    gb_buf_init(&wire);
    if (ok) {
        ok = gb_session_seal(&h->cipher, payload.data, payload.len, h->tx_msg_id,
                             0, NULL, NULL, &wire);
    }
    gb_buf_free(&payload);
    if (ok) {
        h->tx_msg_id++;
        ok = client_send_message(h, wire.data, wire.len);
    }
    gb_buf_free(&wire);
    return ok;
}

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */

static uint16_t read_u16_le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t read_u16_be(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static bool append_business_tlv(gb_buf *out, uint16_t tag,
                                const uint8_t *value, size_t len)
{
    uint8_t length[3];
    size_t length_len = 0;
    if (!gb_var_length_encode((uint16_t)len, length, &length_len)) return false;
    uint8_t tag_bytes[2] = { (uint8_t)(tag >> 8), (uint8_t)(tag & 0xFFu) };
    return gb_buf_append(out, tag_bytes, 2) &&
           gb_buf_append(out, length, length_len) &&
           (len == 0 || gb_buf_append(out, value, len));
}

static bool server_set_bool(gb_server *server, uint8_t service, uint8_t property,
                            bool value)
{
    gb_value v;
    memset(&v, 0, sizeof(v));
    v.type = GB_VALUE_BOOL;
    v.as.b = value;
    return gb_server_set_property(server, service, property, &v, false);
}

static bool server_set_unsigned(gb_server *server, uint8_t service,
                                uint8_t property, uint64_t value)
{
    gb_value v;
    memset(&v, 0, sizeof(v));
    v.type = GB_VALUE_UNSIGNED;
    v.as.u = value;
    return gb_server_set_property(server, service, property, &v, false);
}

static bool server_set_string(gb_server *server, uint8_t service,
                              uint8_t property, const char *value)
{
    gb_value *v = gb_value_new_string(value);
    if (!v) return false;
    bool ok = gb_server_set_property(server, service, property, v, false);
    gb_value_free(v);
    return ok;
}

static uint64_t model_unsigned(const gb_server *server, uint8_t service,
                               uint8_t property, bool *ok)
{
    const gb_value *v = gb_server_get_property_value_const(server, service,
                                                           property);
    uint64_t value = 0;
    bool valid = v && gb_value_as_u64(v, &value);
    if (ok) *ok = valid;
    return valid ? value : 0;
}

static void make_test_config(gb_server_config *config, const GbProduct *product)
{
    gb_server_config_init_from_product(config, product, "Test Lamp");
    for (size_t i = 0; i < sizeof(config->did); i++)
        config->did[i] = (uint8_t)(0x10 + i);
    const char *first10 = "1357924680";
    int check = gb_passcode_check_digit(first10);
    CHECK(check >= 0);
    memcpy(config->static_passcode, first10, 10);
    config->static_passcode[10] = (char)('0' + (check >= 0 ? check : 0));
    config->static_passcode[11] = '\0';
    for (size_t i = 0; i < 16; i++) config->pake_salt[i] = (uint8_t)(0x20 + i);
    config->pake_salt_len = 16;
    config->pake_iterations = 1000;
    config->heartbeat_period = 5;
    config->heartbeat_enabled = true;
    config->auto_report_changes = true;
    config->supports_timed_validation = true;
    config->association_window_initially_open = true;
    config->association_window_duration_sec = 600;
    config->max_failed_attempts = 2;
    config->capability = GB_CAP_SIMULATOR_DEFAULT;
    strcpy(config->product_info_query_id, "1000");
}

static bool append_config(const gb_server_config *config, gb_buf *out)
{
    return gb_buf_append_byte(out, GB_INFO_SUCCESS) &&
           gb_buf_append_byte(out, (uint8_t)config->model_id_len) &&
           gb_buf_append(out, config->model_id, config->model_id_len) &&
           gb_buf_append(out, config->category_code, 3) &&
           gb_buf_append_u32_le(out, config->heartbeat_period) &&
           gb_buf_append_byte(out, config->model_storage_type) &&
           gb_buf_append_byte(out, config->feature) &&
           gb_buf_append_byte(out, (uint8_t)strlen(config->product_info_query_id)) &&
           gb_buf_append(out, config->product_info_query_id,
                         strlen(config->product_info_query_id));
}

/* ------------------------------------------------------------------ */
/* SPAKE2 / association helpers                                        */
/* ------------------------------------------------------------------ */

typedef struct pake_result {
    uint8_t kae[32];
    uint8_t i2r[16];
    uint8_t r2i[16];
    uint8_t challenge[16];
} pake_result;

static bool harness_send_pbkdf(harness *h, uint8_t source, uint8_t has_params,
                               const uint8_t init_random[32],
                               uint8_t req_out[35],
                               uint8_t *rsp, size_t cap, size_t *rsp_len)
{
    uint8_t req[35];
    memcpy(req, init_random, 32);
    req[32] = 0;
    req[33] = source;
    req[34] = has_params;
    if (req_out) memcpy(req_out, req, 35);
    if (!client_send_plain(h, GB_OP_PBKDF_PARAM_REQ, req, sizeof(req))) return false;
    return client_pop_plain(h, rsp, cap, rsp_len);
}

static uint8_t harness_complete_pake(harness *h, const uint8_t req_data[35],
                                     const uint8_t *rsp_payload,
                                     size_t rsp_payload_len,
                                     const char *passcode,
                                     const uint8_t *salt, size_t salt_len,
                                     uint32_t iterations,
                                     bool corrupt_confirm, pake_result *out)
{
    gb_spake2_verifier verifier;
    memset(&verifier, 0, sizeof(verifier));
    if (!gb_spake2_derive_verifier((const uint8_t *)passcode, strlen(passcode),
                                   salt, salt_len, iterations, &verifier)) {
        return 0xFE;
    }
    if (rsp_payload_len < 1) return 0xFD;
    uint8_t context[32];
    gb_spake2_context(req_data, 35, rsp_payload + 1, rsp_payload_len - 1, context);
    uint8_t x[32];
    memset(x, 0, sizeof(x));
    x[31] = 0x33;
    uint8_t pA_comp[33];
    uint8_t pA_uncomp[65];
    if (!gb_spake2_prover_round1(verifier.w0, verifier.w1, x, pA_comp, pA_uncomp))
        return 0xFE;
    if (!client_send_plain(h, GB_OP_PAKE1, pA_comp, sizeof(pA_comp))) return 0xFB;
    uint8_t buf[512];
    size_t len = 0;
    if (!client_pop_plain(h, buf, sizeof(buf), &len)) return 0xFB;
    if (len < 2 || buf[0] != GB_OP_PAKE2) return 0xFA;
    if (buf[1] != GB_ASSOC_SUCCESS) return buf[1];
    if (len != 1 + 1 + 33 + 32) return 0xF9;
    const uint8_t *pB_comp = buf + 2;
    const uint8_t *cB = buf + 35;
    uint8_t cA[32];
    uint8_t kae[32];
    if (!gb_spake2_prover_round2(verifier.w0, verifier.w1, x, pA_uncomp,
                                 pB_comp, 33, cB, context, cA, kae)) {
        return 0xFE;
    }
    if (corrupt_confirm) cA[0] ^= 0xFF;
    if (!client_send_plain(h, GB_OP_PAKE3, cA, sizeof(cA))) return 0xFB;
    if (!client_pop_plain(h, buf, sizeof(buf), &len)) return 0xFB;
    if (len < 2 || buf[0] != GB_OP_PAKE_RESULT) return 0xF8;
    uint8_t status = buf[1];
    if (status == GB_ASSOC_SUCCESS && out) {
        memset(out, 0, sizeof(*out));
        memcpy(out->kae, kae, 32);
        gb_spake2_key_material(kae + 16, out->i2r, out->r2i, out->challenge);
    }
    return status;
}

/* ------------------------------------------------------------------ */
/* Session helpers                                                     */
/* ------------------------------------------------------------------ */

static bool prepare_session_req(const uint8_t ltk[16], uint8_t c_priv[32],
                                uint8_t c_pub[33], uint8_t c_hmac[16])
{
    memset(c_priv, 0, 32);
    c_priv[31] = 0x11;
    gb_p256_point point;
    memset(&point, 0, sizeof(point));
    if (!gb_p256_public_key(c_priv, &point)) return false;
    if (!gb_p256_encode_compressed(&point, c_pub)) return false;
    uint8_t auth_key[32];
    static const uint8_t auth_info[] = "auth_psk";
    gb_hkdf_sha256(ltk, 16, NULL, 0, auth_info, sizeof(auth_info) - 1, auth_key, 32);
    uint8_t mac[32];
    gb_hmac_sha256(auth_key, 32, c_pub, 33, mac);
    memcpy(c_hmac, mac + 16, 16);
    return true;
}

static void build_session_req(const uint8_t ltk_id[4], const uint8_t c_pub[33],
                              const uint8_t c_hmac[16], uint8_t out[54])
{
    out[0] = 0x00;
    memcpy(out + 1, ltk_id, 4);
    memcpy(out + 5, c_pub, 33);
    memcpy(out + 38, c_hmac, 16);
}

static bool establish_session(harness *h, const uint8_t ltk[16],
                              const uint8_t ltk_id[4], uint16_t c_sid,
                              uint32_t utc)
{
    uint8_t c_priv[32];
    uint8_t c_pub[33];
    uint8_t c_hmac[16];
    if (!prepare_session_req(ltk, c_priv, c_pub, c_hmac)) return false;
    uint8_t req[54];
    build_session_req(ltk_id, c_pub, c_hmac, req);
    if (!client_send_plain(h, GB_OP_SESSION_REQ, req, sizeof(req))) return false;
    uint8_t buf[512];
    size_t len = 0;
    if (!client_pop_plain(h, buf, sizeof(buf), &len)) return false;
    if (len != 1 + 1 + 33 + 26) return false;
    if (buf[0] != GB_OP_SESSION_RSP || buf[1] != 0) return false;
    const uint8_t *d_pub = buf + 2;
    const uint8_t *d_finished = buf + 35;
    gb_p256_point d_point;
    memset(&d_point, 0, sizeof(d_point));
    if (!gb_p256_decode_point(d_pub, 33, &d_point)) return false;
    uint8_t secret[32];
    if (!gb_p256_ecdh(c_priv, &d_point, secret)) return false;
    uint8_t km[32];
    static const uint8_t session_info[] = "session";
    gb_hkdf_sha256(secret, 32, ltk, 16, session_info, sizeof(session_info) - 1,
                   km, sizeof(km));
    uint8_t tk[16];
    uint8_t sk[16];
    memcpy(tk, km, 16);
    memcpy(sk, km + 16, 16);
    static const uint8_t nonce_d[12] = { 0x44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t d_plain[18];
    size_t d_plain_len = 0;
    if (!gb_aes_ccm_open(tk, nonce_d, 12, NULL, 0, d_finished, 26, 8,
                         d_plain, &d_plain_len)) {
        return false;
    }
    if (d_plain_len != 18) return false;
    if (memcmp(d_plain, c_hmac, 16) != 0) return false;
    uint16_t d_sid = read_u16_le(d_plain + 16);
    uint8_t finish_plain[22];
    memcpy(finish_plain, c_hmac, 16);
    finish_plain[16] = (uint8_t)(c_sid & 0xFFu);
    finish_plain[17] = (uint8_t)((c_sid >> 8) & 0xFFu);
    finish_plain[18] = (uint8_t)(utc & 0xFFu);
    finish_plain[19] = (uint8_t)((utc >> 8) & 0xFFu);
    finish_plain[20] = (uint8_t)((utc >> 16) & 0xFFu);
    finish_plain[21] = (uint8_t)((utc >> 24) & 0xFFu);
    static const uint8_t nonce_c[12] = { 0x43, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t finish_sealed[30];
    size_t finish_len = 0;
    if (!gb_aes_ccm_seal(tk, nonce_c, 12, NULL, 0, finish_plain, sizeof(finish_plain),
                         8, finish_sealed, &finish_len)) {
        return false;
    }
    if (finish_len != 30) return false;
    if (!client_send_plain(h, GB_OP_SESSION_FINISH, finish_sealed, finish_len))
        return false;
    gb_session_cipher_init(&h->cipher, sk, c_sid, d_sid, 0);
    if (h->ble)
        gb_session_cipher_set_mic_length(&h->cipher, GB_SESSION_MIC_LENGTH_NON_IP);
    h->has_cipher = true;
    h->tx_msg_id = 1;
    h->last_rx_msg_id = 0;
    return true;
}

/* ------------------------------------------------------------------ */
/* Action handlers                                                     */
/* ------------------------------------------------------------------ */

typedef struct action_state {
    gb_server *server;
    int toggle_calls;
    int set_brightness_calls;
    uint64_t last_input;
    bool fail_toggle;
} action_state;

static uint16_t handle_toggle(void *user, uint8_t service_iid, uint8_t action_iid,
                              const gb_value *const *inputs, size_t input_count,
                              gb_value **outputs, size_t output_count)
{
    (void)service_iid;
    (void)action_iid;
    (void)inputs;
    (void)input_count;
    (void)outputs;
    (void)output_count;
    action_state *state = (action_state *)user;
    state->toggle_calls++;
    if (state->fail_toggle) return GB_FEEDBACK_RUNNING_CANNOT_EXECUTE;
    const gb_value *current = gb_server_get_property_value_const(
        state->server, 2, 1);
    bool value = current && current->type == GB_VALUE_BOOL ? current->as.b : false;
    if (!server_set_bool(state->server, 2, 1, !value)) return GB_FEEDBACK_FORMAT_ERROR;
    return GB_FEEDBACK_SUCCESS;
}

static uint16_t handle_set_brightness(void *user, uint8_t service_iid,
                                      uint8_t action_iid,
                                      const gb_value *const *inputs,
                                      size_t input_count,
                                      gb_value **outputs, size_t output_count)
{
    (void)service_iid;
    (void)action_iid;
    action_state *state = (action_state *)user;
    state->set_brightness_calls++;
    if (input_count != 1 || !inputs || !inputs[0]) return GB_FEEDBACK_FORMAT_ERROR;
    uint64_t value = 0;
    if (!gb_value_as_u64(inputs[0], &value)) return GB_FEEDBACK_FORMAT_ERROR;
    state->last_input = value;
    if (!server_set_unsigned(state->server, 2, 2, value))
        return GB_FEEDBACK_VALUE_OUT_OF_RANGE;
    if (output_count >= 1 && outputs)
        outputs[0] = gb_value_new_unsigned(value + 2);
    return GB_FEEDBACK_SUCCESS;
}

/* ------------------------------------------------------------------ */
/* Full stack integration test                                         */
/* ------------------------------------------------------------------ */

#ifdef GB_TEST_CREDENTIALS_JSON
static bool load_credentials_file(gb_credentials *credentials)
{
    FILE *file = fopen(GB_TEST_CREDENTIALS_JSON, "rb");
    if (!file) return false;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }
    long size = ftell(file);
    if (size <= 0) {
        fclose(file);
        return false;
    }
    rewind(file);
    char *json = (char *)malloc((size_t)size + 1);
    if (!json) {
        fclose(file);
        return false;
    }
    size_t read = fread(json, 1, (size_t)size, file);
    fclose(file);
    if (read != (size_t)size) {
        free(json);
        return false;
    }
    json[size] = '\0';
    bool ok = gb_credentials_from_json_text(json, credentials);
    free(json);
    return ok;
}
#endif

static void test_full_flow(void)
{
    gb_credentials credentials;
    memset(&credentials, 0, sizeof(credentials));
    bool have_credentials = false;
#ifdef GB_TEST_CREDENTIALS_JSON
    have_credentials = load_credentials_file(&credentials);
    CHECK(have_credentials);
#endif

    GbProduct *product = make_test_product();
    CHECK(product != NULL);
    if (!product) {
        if (have_credentials) gb_credentials_free(&credentials);
        return;
    }

    gb_server_config config;
    make_test_config(&config, product);
    if (have_credentials) config.credentials = &credentials;

    gb_reliable_config transport_config;
    gb_reliable_config_default(&transport_config);
    /* Large enough for the attestation response, but smaller than the
     * encoded model so LocalModel responses are segmented. */
    transport_config.max_rx_buf = 960;

    harness h;
    CHECK(harness_init(&h, product, &config, &transport_config));
    CHECK(h.server != NULL);

    /* Initial model state. */
    CHECK(server_set_bool(h.server, 2, 1, true));
    CHECK(server_set_unsigned(h.server, 2, 2, 42));
    CHECK(server_set_string(h.server, 2, 4, "lamp"));
    CHECK(server_set_unsigned(h.server, 3, 1, 3));

    action_state actions;
    memset(&actions, 0, sizeof(actions));
    actions.server = h.server;
    CHECK(gb_server_set_action_handler(h.server, 2, 1, handle_toggle, &actions));
    CHECK(gb_server_set_action_handler(h.server, 2, 2, handle_set_brightness, &actions));

    CHECK(harness_sync(&h));

    uint8_t buf[TEST_BUF_SIZE];
    size_t len = 0;

    /* Plain unsupported opcode. */
    CHECK(client_send_plain(&h, 0x77u, NULL, 0));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_UNSUPPORTED);
    CHECK_INT_EQ(buf[1], 0x77u);

    /* Plain product info. */
    CHECK(client_send_plain(&h, GB_OP_PRODUCT_INFO_REQ, NULL, 0));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    gb_buf expected_product;
    gb_buf_init(&expected_product);
    CHECK(append_config(&config, &expected_product));
    CHECK_INT_EQ(len, 1 + expected_product.len);
    CHECK_INT_EQ(buf[0], GB_OP_PRODUCT_INFO_RSP);
    if (len == 1 + expected_product.len) {
        CHECK_BYTES_EQ(buf + 1, expected_product.data, expected_product.len);
    }
    gb_buf_free(&expected_product);

    /* Plain local model, multi-segment transfer. */
    CHECK(client_send_plain(&h, GB_OP_LOCAL_MODEL_REQ, (const uint8_t *)"\0\0\0\0", 4));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_LOCAL_MODEL_RSP);
    CHECK_INT_EQ(buf[1], GB_INFO_MISSING_PARAM);

    const gb_server_config *server_config = gb_server_get_config(h.server);
    CHECK(server_config != NULL);
    gb_buf encoded_model;
    gb_buf_init(&encoded_model);
    gb_runtime_model runtime_model;
    CHECK(gb_runtime_model_build(product, &runtime_model));
    CHECK(gb_runtime_encode_cbor(&runtime_model, server_config->model_id,
                                 server_config->model_id_len, &encoded_model));
    gb_runtime_model_free(&runtime_model);
    CHECK(encoded_model.len > 0 && encoded_model.len <= 8192);

    uint8_t model_req[8];
    model_req[0] = 7;
    model_req[1] = 0;
    model_req[2] = 0;
    model_req[3] = 0;
    model_req[4] = 0;
    model_req[5] = 0;
    model_req[6] = 0;
    model_req[7] = 0;
    CHECK(client_send_plain(&h, GB_OP_LOCAL_MODEL_REQ, model_req, sizeof(model_req)));

    uint8_t collected[8192];
    size_t collected_len = 0;
    size_t segment_count = 0;
    while (collected_len < encoded_model.len && segment_count < 128) {
        CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
        if (len < 3) break;
        CHECK_INT_EQ(buf[0], GB_OP_LOCAL_MODEL_RSP);
        const uint8_t *body = buf + 1;
        size_t body_len = len - 1;
        CHECK_INT_EQ(body[0], GB_INFO_SUCCESS);
        size_t field_off = segment_count == 0 ? 34 : 1;
        if (body_len < field_off + 14) {
            CHECK(false);
            break;
        }
        if (segment_count == 0) {
            CHECK_INT_EQ(body[1], server_config->model_storage_type);
            uint8_t digest[32];
            gb_sha256(encoded_model.data, encoded_model.len, digest);
            CHECK_BYTES_EQ(body + 2, digest, 32);
        }
        uint32_t job_id = read_u32_le(body + field_off);
        uint32_t total = read_u32_le(body + field_off + 4);
        uint32_t offset = read_u32_le(body + field_off + 8);
        uint16_t seg_len = read_u16_le(body + field_off + 12);
        size_t data_off = field_off + 14;
        CHECK_INT_EQ(job_id, 7);
        CHECK_INT_EQ(total, encoded_model.len);
        CHECK_INT_EQ(offset, collected_len);
        CHECK_INT_EQ(seg_len, body_len - data_off);
        if (body_len < data_off || seg_len > body_len - data_off ||
            collected_len + seg_len > sizeof(collected)) {
            CHECK(false);
            break;
        }
        memcpy(collected + collected_len, body + data_off, seg_len);
        collected_len += seg_len;
        segment_count++;
    }
    CHECK_INT_EQ(collected_len, encoded_model.len);
    if (collected_len == encoded_model.len && encoded_model.len <= sizeof(collected)) {
        CHECK_BYTES_EQ(collected, encoded_model.data, encoded_model.len);
    }
    CHECK(segment_count >= 2);

    /* Offset errors. */
    uint32_t model_total = (uint32_t)encoded_model.len;
    model_req[4] = (uint8_t)(model_total & 0xFFu);
    model_req[5] = (uint8_t)((model_total >> 8) & 0xFFu);
    model_req[6] = (uint8_t)((model_total >> 16) & 0xFFu);
    model_req[7] = (uint8_t)((model_total >> 24) & 0xFFu);
    CHECK(client_send_plain(&h, GB_OP_LOCAL_MODEL_REQ, model_req, sizeof(model_req)));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_LOCAL_MODEL_RSP);
    CHECK_INT_EQ(buf[1], GB_INFO_PROFILE_OFFSET_ERROR);

    gb_buf_free(&encoded_model);

    /* Unsupported passcode source. */
    uint8_t init_random[32];
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0x40 + i);
    CHECK(harness_send_pbkdf(&h, 0x05u, 0, init_random, NULL, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_PARAM_INVALID);

    /* Valid static-passcode PBKDF -> PAKE -> optional attestation. */
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0x50 + i);
    uint8_t req_data[35];
    CHECK(harness_send_pbkdf(&h, 0x03u, 0, init_random, req_data, buf, sizeof(buf), &len));
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
    CHECK_INT_EQ(len, 1 + 1 + 32 + 32 + 4 + 1 + 16);
    CHECK_BYTES_EQ(buf + 2, init_random, 32);
    uint32_t iterations = read_u32_le(buf + 66);
    uint8_t salt_len = buf[70];
    CHECK_INT_EQ(iterations, config.pake_iterations);
    CHECK_INT_EQ(salt_len, config.pake_salt_len);
    if (len == 87 && salt_len == config.pake_salt_len) {
        CHECK_BYTES_EQ(buf + 71, config.pake_salt, salt_len);
    }

    pake_result pake;
    memset(&pake, 0, sizeof(pake));
    uint8_t pake_status = harness_complete_pake(&h, req_data, buf, len,
                                                config.static_passcode,
                                                config.pake_salt, salt_len,
                                                iterations, false, &pake);
    CHECK_INT_EQ(pake_status, GB_ASSOC_SUCCESS);

    if (have_credentials) {
        uint8_t nonce[16];
        for (size_t i = 0; i < sizeof(nonce); i++) nonce[i] = (uint8_t)(0x60 + i);
        uint8_t attest_plain[17];
        memcpy(attest_plain, nonce, 16);
        attest_plain[16] = 0x01; /* request certificate chain */
        static const uint8_t nonce_req[12] = { 0x41, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        uint8_t attest_sealed[25];
        size_t attest_sealed_len = 0;
        CHECK(gb_aes_ccm_seal(pake.i2r, nonce_req, 12, NULL, 0, attest_plain,
                              sizeof(attest_plain), 8, attest_sealed,
                              &attest_sealed_len));
        CHECK_INT_EQ(attest_sealed_len, 25);
        CHECK(client_send_plain(&h, GB_OP_ATTEST_REQ, attest_sealed, attest_sealed_len));
        CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
        CHECK_INT_EQ(buf[0], GB_OP_ATTEST_RSP);
        CHECK(len >= 2);
        CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
        size_t saved_len = len;
        uint8_t saved_response[4096];
        CHECK(saved_len <= sizeof(saved_response));
        if (saved_len <= sizeof(saved_response))
            memcpy(saved_response, buf, saved_len);

        static const uint8_t nonce_resp[12] = { 0x42, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        uint8_t attest_out[4096];
        size_t attest_out_len = 0;
        CHECK(len >= 2);
        bool opened = len >= 2 &&
                      gb_aes_ccm_open(pake.r2i, nonce_resp, 12, NULL, 0,
                                      buf + 2, len - 2, 8, attest_out,
                                      &attest_out_len);
        CHECK(opened);
        if (opened) {
            CHECK_INT_EQ(attest_out_len, 64 + 2 + credentials.cert_chain_len);
            if (attest_out_len >= 66) {
                uint16_t chain_len = read_u16_be(attest_out + 64);
                CHECK_INT_EQ(chain_len, credentials.cert_chain_len);
                if (chain_len == credentials.cert_chain_len &&
                    attest_out_len >= (size_t)66 + chain_len) {
                    CHECK_BYTES_EQ(attest_out + 66, credentials.cert_chain_der, chain_len);
                }
            }
            bool any_signature = false;
            for (size_t i = 0; i < 64 && i < attest_out_len; i++)
                if (attest_out[i] != 0) any_signature = true;
            CHECK(any_signature);
        }

        /* Replay of the identical AttestReq returns the cached response. */
        CHECK(client_send_plain(&h, GB_OP_ATTEST_REQ, attest_sealed, attest_sealed_len));
        CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
        CHECK_INT_EQ(len, saved_len);
        if (len == saved_len && saved_len <= sizeof(saved_response)) {
            CHECK_BYTES_EQ(buf, saved_response, saved_len);
        }
    }

    /* Provisioning (TLV8 sealed with sk = HKDF("provision")[16..31]). */
    uint8_t provision_km[32];
    static const uint8_t provision_info[] = "provision";
    gb_hkdf_sha256(pake.kae + 16, 16, pake.kae, 32,
                   provision_info, sizeof(provision_info) - 1,
                   provision_km, sizeof(provision_km));
    uint8_t ltk[16];
    uint8_t sk[16];
    memcpy(ltk, provision_km, 16);
    memcpy(sk, provision_km + 16, 16);

    uint8_t unit_id[11];
    for (size_t i = 0; i < sizeof(unit_id); i++) unit_id[i] = (uint8_t)(0xA1 + i);
    const char *unit_name_text = "LivingRoomLamp";
    uint8_t unit_name16[16];
    memset(unit_name16, 0, sizeof(unit_name16));
    memcpy(unit_name16, unit_name_text, strlen(unit_name_text));

    uint8_t utc_bytes[4];
    uint32_t utc_value = TEST_UTC_PROVISION;
    utc_bytes[0] = (uint8_t)(utc_value & 0xFFu);
    utc_bytes[1] = (uint8_t)((utc_value >> 8) & 0xFFu);
    utc_bytes[2] = (uint8_t)((utc_value >> 16) & 0xFFu);
    utc_bytes[3] = (uint8_t)((utc_value >> 24) & 0xFFu);

    gb_tlv_list provision_tlvs;
    gb_tlv_list_init(&provision_tlvs);
    bool tlv_ok = gb_tlv_list_add(&provision_tlvs, 0x00, config.did, 11) &&
                  gb_tlv_list_add(&provision_tlvs, 0x01, utc_bytes, 4) &&
                  gb_tlv_list_add(&provision_tlvs, 0x02, unit_id, 11) &&
                  gb_tlv_list_add(&provision_tlvs, 0x03, unit_name16,
                                  strlen(unit_name_text));
    CHECK(tlv_ok);
    gb_buf provision_plain;
    gb_buf_init(&provision_plain);
    CHECK(gb_tlv8_encode(&provision_tlvs, &provision_plain));
    gb_tlv_list_free(&provision_tlvs);

    static const uint8_t nonce_prov[12] = { 0x43, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t provision_sealed[512];
    size_t provision_sealed_len = 0;
    CHECK(gb_aes_ccm_seal(sk, nonce_prov, 12, NULL, 0, provision_plain.data,
                          provision_plain.len, 8, provision_sealed,
                          &provision_sealed_len));
    CHECK_INT_EQ(provision_sealed_len, provision_plain.len + 8);
    gb_buf_free(&provision_plain);

    CHECK(client_send_plain(&h, GB_OP_PROVISION_CONFIG, provision_sealed,
                            provision_sealed_len));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(buf[0], GB_OP_PROVISION_RESULT);
    CHECK(len >= 2);
    CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
    CHECK_INT_EQ(len, 1 + 1 + 12);
    uint8_t provision_rsp[64];
    size_t provision_rsp_len = len;
    CHECK(provision_rsp_len <= sizeof(provision_rsp));
    if (provision_rsp_len <= sizeof(provision_rsp))
        memcpy(provision_rsp, buf, provision_rsp_len);

    uint8_t ltk_digest[32];
    gb_sha256(ltk, sizeof(ltk), ltk_digest);
    uint8_t ltk_id[4];
    memcpy(ltk_id, ltk_digest, 4);

    if (len == 14) {
        static const uint8_t nonce_result[12] = { 0x44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        uint8_t result_plain[4];
        size_t result_len = 0;
        CHECK(gb_aes_ccm_open(sk, nonce_result, 12, NULL, 0, buf + 2, 12, 8,
                              result_plain, &result_len));
        CHECK_INT_EQ(result_len, 4);
        if (result_len == 4) CHECK_BYTES_EQ(result_plain, ltk_id, 4);
    }

    /* Cached ProvisionResult is replayed for an identical request. */
    CHECK(client_send_plain(&h, GB_OP_PROVISION_CONFIG, provision_sealed,
                            provision_sealed_len));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, provision_rsp_len);
    if (len == provision_rsp_len && len <= sizeof(provision_rsp)) {
        CHECK_BYTES_EQ(buf, provision_rsp, len);
    }

    CHECK_INT_EQ(gb_server_acl_count(h.server), 1);
    const gb_acl_record *record = gb_server_acl_at(h.server, 0);
    CHECK(record != NULL);
    if (record) {
        static const uint8_t special_ctr[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
        CHECK_BYTES_EQ(record->ltk_id, ltk_id, 4);
        CHECK_BYTES_EQ(record->cfg_ltk_id, ltk_id, 4);
        CHECK_BYTES_EQ(record->ltk, ltk, 16);
        CHECK_INT_EQ(record->permission, GB_ACL_PERMISSION_ALL);
        CHECK_BYTES_EQ(record->ctr_id, special_ctr, 8);
        CHECK_BYTES_EQ(record->unit_id, unit_id, 11);
        CHECK_BYTES_EQ(record->unit_name, unit_name16, 16);
    }

    gb_server_snapshot snapshot;
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK(!snapshot.window_open);
    CHECK_INT_EQ(snapshot.acl_count, 1);
    CHECK(snapshot.time_synced);
    CHECK(snapshot.current_utc >= TEST_UTC_PROVISION);

    /* Window is closed after provisioning. */
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0x70 + i);
    CHECK(harness_send_pbkdf(&h, 0x03u, 0, init_random, NULL, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_WINDOW_CLOSED);

    /* SessionReq negative cases. */
    uint8_t c_priv[32];
    uint8_t c_pub[33];
    uint8_t c_hmac[16];
    CHECK(prepare_session_req(ltk, c_priv, c_pub, c_hmac));
    uint8_t session_req[54];
    uint8_t bad_ltk_id[4];
    memcpy(bad_ltk_id, ltk_id, 4);
    bad_ltk_id[0] ^= 0xFFu;
    build_session_req(bad_ltk_id, c_pub, c_hmac, session_req);
    CHECK(client_send_plain(&h, GB_OP_SESSION_REQ, session_req, sizeof(session_req)));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_SESSION_RSP);
    CHECK_INT_EQ(buf[1], GB_SESSION_ERR_LTK_NOT_FOUND);

    build_session_req(ltk_id, c_pub, c_hmac, session_req);
    session_req[53] ^= 0x01u;
    CHECK(client_send_plain(&h, GB_OP_SESSION_REQ, session_req, sizeof(session_req)));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_SESSION_RSP);
    CHECK_INT_EQ(buf[1], GB_SESSION_ERR_AUTH_FAILED);

    CHECK(establish_session(&h, ltk, ltk_id, 0x1234u, TEST_UTC_SESSION));
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.session_count, 1);
    CHECK(snapshot.time_synced);
    CHECK(snapshot.current_utc >= TEST_UTC_SESSION);

    /* Encrypted ProductInfo. */
    CHECK(client_session_send(&h, GB_OP_PRODUCT_INFO_REQ, NULL, 0));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    gb_buf expected_encrypted_product;
    gb_buf_init(&expected_encrypted_product);
    CHECK(append_config(&config, &expected_encrypted_product));
    CHECK_INT_EQ(len, 1 + expected_encrypted_product.len);
    CHECK_INT_EQ(buf[0], GB_OP_PRODUCT_INFO_RSP);
    if (len == 1 + expected_encrypted_product.len) {
        CHECK_BYTES_EQ(buf + 1, expected_encrypted_product.data,
                       expected_encrypted_product.len);
    }
    gb_buf_free(&expected_encrypted_product);

    /* Encrypted unsupported opcode. */
    CHECK(client_session_send(&h, 0x77u, NULL, 0));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_UNSUPPORTED);
    CHECK_INT_EQ(buf[1], 0x77u);

    /* PropertyRead: single property. */
    uint8_t read_single[3] = { 0x01u, 0x02u, 0x02u };
    CHECK(client_session_send(&h, GB_OP_PROPERTY_READ_REQ, read_single,
                              sizeof(read_single)));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x59, 0x01, 0x00, 0x02, 0x02, 0x01, 42 };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    /* PropertyRead: all properties, including a write-only failure. */
    uint8_t read_all[3] = { 0x02u, 0x00u, 0x00u };
    CHECK(client_session_send(&h, GB_OP_PROPERTY_READ_REQ, read_all, sizeof(read_all)));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK(len >= 3);
    if (len >= 3) {
        CHECK_INT_EQ(buf[0], GB_OP_PROPERTY_READ_RSP);
        CHECK_INT_EQ(buf[1], 0x02u);
        CHECK_INT_EQ(buf[2], GB_RET_PARTIAL_SUCCESS);
        size_t off = 3;
        int entry_count = 0;
        uint16_t tags[6];
        size_t lengths[6];
        const uint8_t *values[6];
        while (off + 2 <= len) {
            uint16_t tag = (uint16_t)(((uint16_t)buf[off] << 8) | buf[off + 1]);
            off += 2;
            size_t value_len = 0;
            const uint8_t *value = NULL;
            if (off < len && buf[off] == 0x00) {
                /* Failure entry: tag, 0x00 length marker, feedback LE16. */
                if (off + 3 > len) break;
                value = buf + off + 1;
                value_len = 2;
                off += 3;
            } else {
                uint16_t decoded_len = 0;
                size_t before = off;
                if (!gb_var_length_decode(buf, len, &off, &decoded_len)) break;
                (void)before;
                value = buf + off;
                value_len = decoded_len;
                off += decoded_len;
            }
            if (entry_count < 6) {
                tags[entry_count] = tag;
                lengths[entry_count] = value_len;
                values[entry_count] = value;
            }
            entry_count++;
        }
        CHECK_INT_EQ(off, len);
        CHECK_INT_EQ(entry_count, 6);
        if (entry_count == 6) {
            CHECK_INT_EQ(tags[0], 0x0201);
            CHECK_INT_EQ(lengths[0], 1);
            if (lengths[0] == 1) CHECK_INT_EQ(values[0][0], 1);
            CHECK_INT_EQ(tags[1], 0x0202);
            CHECK_INT_EQ(lengths[1], 1);
            if (lengths[1] == 1) CHECK_INT_EQ(values[1][0], 42);
            CHECK_INT_EQ(tags[2], 0x0203);
            CHECK_INT_EQ(lengths[2], 1);
            if (lengths[2] == 1) CHECK_INT_EQ(values[2][0], 0);
            CHECK_INT_EQ(tags[3], 0x0204);
            CHECK_INT_EQ(lengths[3], 4);
            if (lengths[3] == 4) CHECK_BYTES_EQ(values[3], "lamp", 4);
            CHECK_INT_EQ(tags[4], 0x0205);
            CHECK_INT_EQ(lengths[4], 2);
            if (lengths[4] == 2) {
                CHECK_INT_EQ(read_u16_le(values[4]),
                             GB_FEEDBACK_PROPERTY_NOT_READABLE);
            }
            CHECK_INT_EQ(tags[5], 0x0301);
            CHECK_INT_EQ(lengths[5], 2);
            if (lengths[5] == 2) {
                CHECK_BYTES_EQ(values[5], (const uint8_t *)"\x03\x00", 2);
            }
        }
    }

    /* PropertyRead: unknown property. */
    uint8_t read_unknown[3] = { 0x03u, 0x02u, 0x99u };
    CHECK(client_session_send(&h, GB_OP_PROPERTY_READ_REQ, read_unknown,
                              sizeof(read_unknown)));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x59, 0x03, 0x01, 0x02, 0x99, 0x00, 0x03, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    /* PropertyWrite: partial success with auto reports. */
    gb_buf write_entries;
    gb_buf_init(&write_entries);
    uint8_t val_one = 1;
    uint8_t val_sixty = 60;
    uint8_t val_zero = 0;
    bool ok = append_business_tlv(&write_entries, 0x0201, &val_one, 1) &&
              append_business_tlv(&write_entries, 0x0202, &val_sixty, 1) &&
              append_business_tlv(&write_entries, 0x0203, &val_one, 1) &&
              append_business_tlv(&write_entries, 0x0299, &val_zero, 1);
    CHECK(ok);
    gb_buf write_data;
    gb_buf_init(&write_data);
    CHECK(gb_buf_append_byte(&write_data, 0x10u));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5B, 0x10, GB_RET_PARTIAL_SUCCESS,
            0x02, 0x03, 0x00, 0x05, 0x00,
            0x02, 0x99, 0x00, 0x03, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x60, 0x02, 0x01, 0x01, 0x01 };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x60, 0x02, 0x02, 0x01, 60 };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    bool model_ok = false;
    CHECK_INT_EQ(model_unsigned(h.server, 2, 2, &model_ok), 60);
    CHECK(model_ok);

    /* PropertyWrite: out of range. */
    gb_buf_init(&write_entries);
    uint8_t val_150 = 150;
    CHECK(append_business_tlv(&write_entries, 0x0202, &val_150, 1));
    gb_buf_init(&write_data);
    CHECK(gb_buf_append_byte(&write_data, 0x11u));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5B, 0x11, GB_RET_FAILURE,
            0x02, 0x02, 0x00, 0x0A, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(h.incoming.count, 0);

    /* PropertyWrite: wrong wire format. */
    gb_buf_init(&write_entries);
    uint8_t two_bytes[2] = { 1, 2 };
    CHECK(append_business_tlv(&write_entries, 0x0202, two_bytes, 2));
    gb_buf_init(&write_data);
    CHECK(gb_buf_append_byte(&write_data, 0x12u));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5B, 0x12, GB_RET_FAILURE,
            0x02, 0x02, 0x00, 0x02, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    /* PropertyWrite: write-only property and string property succeed. */
    gb_buf_init(&write_entries);
    uint8_t val_seven = 7;
    CHECK(append_business_tlv(&write_entries, 0x0205, &val_seven, 1));
    gb_buf_init(&write_data);
    CHECK(gb_buf_append_byte(&write_data, 0x13u));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x5B, 0x13, GB_RET_SUCCESS };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(model_unsigned(h.server, 2, 5, &model_ok), 7);
    CHECK(model_ok);

    gb_buf_init(&write_entries);
    CHECK(append_business_tlv(&write_entries, 0x0204, (const uint8_t *)"desk", 4));
    gb_buf_init(&write_data);
    CHECK(gb_buf_append_byte(&write_data, 0x14u));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x5B, 0x14, GB_RET_SUCCESS };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(h.incoming.count, 0);

    /* TimedPropertyWrite: future valid time succeeds. */
    gb_buf_init(&write_entries);
    uint8_t val_seventy = 70;
    CHECK(append_business_tlv(&write_entries, 0x0202, &val_seventy, 1));
    uint8_t timed_data[1 + 4];
    timed_data[0] = 0x20u;
    uint32_t future_time = TEST_FUTURE_TIME;
    timed_data[1] = (uint8_t)(future_time & 0xFFu);
    timed_data[2] = (uint8_t)((future_time >> 8) & 0xFFu);
    timed_data[3] = (uint8_t)((future_time >> 16) & 0xFFu);
    timed_data[4] = (uint8_t)((future_time >> 24) & 0xFFu);
    gb_buf_init(&write_data);
    CHECK(gb_buf_append(&write_data, timed_data, sizeof(timed_data)));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_TIMED_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x5B, 0x20, GB_RET_SUCCESS };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x60, 0x02, 0x02, 0x01, 70 };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(model_unsigned(h.server, 2, 2, &model_ok), 70);

    /* TimedPropertyWrite: expired valid time. */
    gb_buf_init(&write_entries);
    uint8_t val_eighty = 80;
    CHECK(append_business_tlv(&write_entries, 0x0202, &val_eighty, 1));
    gb_buf_init(&write_data);
    uint8_t expired_data[5] = { 0x21u, 0xE8u, 0x03u, 0x00u, 0x00u };
    CHECK(gb_buf_append(&write_data, expired_data, sizeof(expired_data)));
    CHECK(gb_buf_append(&write_data, write_entries.data, write_entries.len));
    gb_buf_free(&write_entries);
    CHECK(client_session_send(&h, GB_OP_TIMED_PROPERTY_WRITE_REQ, write_data.data,
                              write_data.len));
    gb_buf_free(&write_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x5B, 0x21, GB_RET_VALID_TIME_EXPIRED };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(h.incoming.count, 0);
    CHECK_INT_EQ(model_unsigned(h.server, 2, 2, &model_ok), 70);

    /* Action: toggle with no inputs/outputs. */
    gb_buf action_data;
    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x30u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 1));
    CHECK(gb_buf_append_byte(&action_data, 0));
    CHECK(client_session_send(&h, GB_OP_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x30, GB_RET_SUCCESS, 0x02, 0x01, 0x00, 0x00, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(actions.toggle_calls, 1);
    {
        const gb_value *v = gb_server_get_property_value_const(h.server, 2, 1);
        CHECK(v != NULL && v->type == GB_VALUE_BOOL && !v->as.b);
    }

    /* Timed action: future valid time succeeds and toggles power back on. */
    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x31u));
    CHECK(gb_buf_append_u32_le(&action_data, future_time));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 1));
    CHECK(gb_buf_append_byte(&action_data, 0));
    CHECK(client_session_send(&h, GB_OP_TIMED_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x31, GB_RET_SUCCESS, 0x02, 0x01, 0x00, 0x00, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(actions.toggle_calls, 2);
    {
        const gb_value *v = gb_server_get_property_value_const(h.server, 2, 1);
        CHECK(v != NULL && v->type == GB_VALUE_BOOL && v->as.b);
    }

    /* Timed action: expired valid time does not invoke the handler. */
    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x32u));
    CHECK(gb_buf_append_u32_le(&action_data, 1000u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 1));
    CHECK(gb_buf_append_byte(&action_data, 0));
    CHECK(client_session_send(&h, GB_OP_TIMED_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x5E, 0x32, GB_RET_VALID_TIME_EXPIRED };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(actions.toggle_calls, 2);

    /* Action: set-brightness with one input and one output. */
    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x33u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 3));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 1));
    CHECK(gb_buf_append_byte(&action_data, 40));
    CHECK(client_session_send(&h, GB_OP_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x33, GB_RET_SUCCESS, 0x02, 0x02, 0x03, 0x02, 0x01, 42
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(actions.set_brightness_calls, 1);
    CHECK_INT_EQ(actions.last_input, 40);
    CHECK_INT_EQ(model_unsigned(h.server, 2, 2, &model_ok), 40);

    /* Action failures: unknown action, missing input, out-of-range input,
     * handler failure. */
    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x34u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 9));
    CHECK(gb_buf_append_byte(&action_data, 0));
    CHECK(client_session_send(&h, GB_OP_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x34, GB_RET_FAILURE, 0x02, 0x09, 0x00, 0x04, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x35u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 0));
    CHECK(client_session_send(&h, GB_OP_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x35, GB_RET_FAILURE, 0x02, 0x02, 0x00, 0x02, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x36u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 3));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 1));
    CHECK(gb_buf_append_byte(&action_data, 150));
    CHECK(client_session_send(&h, GB_OP_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x36, GB_RET_FAILURE, 0x02, 0x02, 0x00, 0x0A, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    actions.fail_toggle = true;
    gb_buf_init(&action_data);
    CHECK(gb_buf_append_byte(&action_data, 0x37u));
    CHECK(gb_buf_append_byte(&action_data, 2));
    CHECK(gb_buf_append_byte(&action_data, 1));
    CHECK(gb_buf_append_byte(&action_data, 0));
    CHECK(client_session_send(&h, GB_OP_ACTION_INVOKE_REQ, action_data.data,
                              action_data.len));
    gb_buf_free(&action_data);
    actions.fail_toggle = false;
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x5E, 0x37, GB_RET_FAILURE, 0x02, 0x01, 0x00, 0x0D, 0x00
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK_INT_EQ(actions.toggle_calls, 3);

    /* Local property report / event APIs. */
    CHECK(server_set_unsigned(h.server, 2, 2, 80));
    {
        gb_value *v = gb_value_new_unsigned(80);
        CHECK(v != NULL);
        bool set_ok = v && gb_server_set_property(h.server, 2, 2, v, true);
        CHECK(set_ok);
        gb_value_free(v);
    }
    uint64_t now = gb_platform_monotonic_ms();
    CHECK(harness_pump(&h, now));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x60, 0x02, 0x02, 0x01, 80 };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    /* Non-notify property does not emit a report. */
    CHECK(server_set_unsigned(h.server, 2, 3, 2));
    {
        gb_value *v = gb_value_new_unsigned(2);
        CHECK(v != NULL);
        bool set_ok = v && gb_server_set_property(h.server, 2, 3, v, true);
        CHECK(set_ok);
        gb_value_free(v);
    }
    now = gb_platform_monotonic_ms();
    CHECK(harness_pump(&h, now));
    CHECK_INT_EQ(h.incoming.count, 0);

    gb_server_report_property(h.server, 2, 1);
    now = gb_platform_monotonic_ms();
    CHECK(harness_pump(&h, now));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = { 0x60, 0x02, 0x01, 0x01, 0x01 };
        /* Power was toggled twice by the actions, back to true. */
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    CHECK(gb_server_emit_event(h.server, 2, 1, NULL));
    now = gb_platform_monotonic_ms();
    CHECK(harness_pump(&h, now));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x61, 0x02, 0x01, 0x03, 0x02, 0x01, 80
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }

    {
        gb_value *arg = gb_value_new_unsigned(55);
        const gb_value *args[1] = { arg };
        CHECK(gb_server_emit_event(h.server, 2, 1, args));
        gb_value_free(arg);
    }
    now = gb_platform_monotonic_ms();
    CHECK(harness_pump(&h, now));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t expected[] = {
            0x61, 0x02, 0x01, 0x03, 0x02, 0x01, 55
        };
        CHECK_INT_EQ(len, (int)sizeof(expected));
        if (len == (int)sizeof(expected)) CHECK_BYTES_EQ(buf, expected, sizeof(expected));
    }
    CHECK(!gb_server_emit_event(h.server, 2, 9, NULL));

    /* Heartbeat emitted by server tick. */
    CHECK_INT_EQ(h.to_server.count, 0);
    CHECK_INT_EQ(h.to_client.count, 0);
    now = gb_platform_monotonic_ms();
    gb_server_tick(h.server, now + 6000);
    CHECK(harness_pump(&h, now + 6000));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 1);
    if (len == 1) CHECK_INT_EQ(buf[0], GB_OP_HEARTBEAT);

    /* AssocQuery modes 1 and 2. */
    uint8_t query_mode = 0x01;
    CHECK(client_session_send(&h, GB_OP_ASSOC_QUERY_REQ, &query_mode, 1));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 6);
    if (len == 6) {
        CHECK_INT_EQ(buf[0], GB_OP_ASSOC_QUERY_RSP);
        CHECK_INT_EQ(buf[1], 1);
        CHECK_BYTES_EQ(buf + 2, ltk_id, 4);
    }

    query_mode = 0x02;
    CHECK(client_session_send(&h, GB_OP_ASSOC_QUERY_REQ, &query_mode, 1));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    {
        static const uint8_t special_ctr[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
        CHECK_INT_EQ(len, 1 + 1 + 44);
        if (len == 1 + 1 + 44) {
            CHECK_INT_EQ(buf[0], GB_OP_ASSOC_QUERY_RSP);
            CHECK_INT_EQ(buf[1], 1);
            CHECK_BYTES_EQ(buf + 2, ltk_id, 4);
            CHECK_BYTES_EQ(buf + 6, ltk_id, 4);
            CHECK_INT_EQ(buf[10], GB_ACL_PERMISSION_ALL);
            CHECK_BYTES_EQ(buf + 11, special_ctr, 8);
            CHECK_BYTES_EQ(buf + 19, unit_id, 11);
            CHECK_BYTES_EQ(buf + 30, unit_name16, 16);
        }
    }

    /* SessionClose drops the session without a response. */
    uint8_t close_reason = 0x00;
    CHECK(client_session_send(&h, GB_OP_SESSION_CLOSE, &close_reason, 1));
    CHECK_INT_EQ(h.incoming.count, 0);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.session_count, 0);

    /* Re-establish a session and test AssocDelete. */
    CHECK(establish_session(&h, ltk, ltk_id, 0x2222u, TEST_UTC_SESSION_2));
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.session_count, 1);
    CHECK(snapshot.current_utc >= TEST_UTC_SESSION_2);

    uint8_t delete_data[5];
    delete_data[0] = 1;
    memcpy(delete_data + 1, bad_ltk_id, 4);
    CHECK(client_session_send(&h, GB_OP_ASSOC_DELETE_REQ, delete_data,
                              sizeof(delete_data)));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 7);
    if (len == 7) {
        CHECK_INT_EQ(buf[0], GB_OP_ASSOC_DELETE_RSP);
        CHECK_INT_EQ(buf[1], 1);
        CHECK_BYTES_EQ(buf + 2, bad_ltk_id, 4);
        CHECK_INT_EQ(buf[6], 1);
    }
    CHECK_INT_EQ(gb_server_acl_count(h.server), 1);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.session_count, 1);

    delete_data[0] = 1;
    memcpy(delete_data + 1, ltk_id, 4);
    CHECK(client_session_send(&h, GB_OP_ASSOC_DELETE_REQ, delete_data,
                              sizeof(delete_data)));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 7);
    if (len == 7) {
        CHECK_INT_EQ(buf[0], GB_OP_ASSOC_DELETE_RSP);
        CHECK_INT_EQ(buf[1], 1);
        CHECK_BYTES_EQ(buf + 2, ltk_id, 4);
        CHECK_INT_EQ(buf[6], 0);
    }
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 1 + 11 + 16);
    if (len == 1 + 11 + 16) {
        CHECK_INT_EQ(buf[0], GB_OP_ASSOC_DELETE_NOTIFY);
        CHECK_BYTES_EQ(buf + 1, unit_id, 11);
        CHECK_BYTES_EQ(buf + 12, unit_name16, 16);
    }

    /* Last ACL record deleted -> factory reset, window re-opens. */
    CHECK_INT_EQ(gb_server_acl_count(h.server), 0);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.acl_count, 0);
    CHECK_INT_EQ(snapshot.session_count, 0);
    CHECK(snapshot.window_open);
    CHECK(!snapshot.time_synced);
    CHECK_INT_EQ(snapshot.failed_attempts, 0);
    {
        const gb_value *power = gb_server_get_property_value_const(h.server, 2, 1);
        CHECK(power != NULL && power->type == GB_VALUE_BOOL && !power->as.b);
        bool ok_val = false;
        CHECK_INT_EQ(model_unsigned(h.server, 2, 2, &ok_val), 0);
        CHECK(ok_val);
        const gb_value *name = gb_server_get_property_value_const(h.server, 2, 4);
        size_t name_len = 99;
        const char *name_text = name ? gb_value_string(name, &name_len) : NULL;
        CHECK(name_text != NULL && name_len == 0);
    }

    harness_free(&h);
    GbProduct_Delete(product);
    if (have_credentials) gb_credentials_free(&credentials);
}

/* ------------------------------------------------------------------ */
/* Association error paths                                             */
/* ------------------------------------------------------------------ */

static void test_association_errors(void)
{
    GbProduct *product = make_test_product();
    CHECK(product != NULL);
    if (!product) return;

    gb_server_config config;
    make_test_config(&config, product);
    config.credentials = NULL;
    config.max_failed_attempts = 2;

    harness h;
    CHECK(harness_init(&h, product, &config, NULL));
    CHECK(harness_sync(&h));

    gb_server_snapshot snapshot;
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK(snapshot.window_open);
    CHECK_INT_EQ(snapshot.max_failed_attempts, 2);
    CHECK_INT_EQ(snapshot.failed_attempts, 0);

    uint8_t buf[512];
    size_t len = 0;
    uint8_t init_random[32];
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0x80 + i);

    /* Malformed PBKDFParamReq length -> paramInvalid. */
    uint8_t short_req[3] = { 1, 2, 3 };
    CHECK(client_send_plain(&h, GB_OP_PBKDF_PARAM_REQ, short_req, sizeof(short_req)));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_PARAM_INVALID);

    /* hasParams = 1: response omits salt and iterations. */
    uint8_t req_data[35];
    CHECK(harness_send_pbkdf(&h, 0x03u, 1, init_random, req_data,
                             buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 1 + 1 + 32 + 32);
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
    CHECK_BYTES_EQ(buf + 2, init_random, 32);

    /* Invalid compressed point in Pake1 -> Pake2 paramInvalid, no failure count. */
    uint8_t bad_point[33];
    memset(bad_point, 0, sizeof(bad_point));
    bad_point[0] = 0x05;
    CHECK(client_send_plain(&h, GB_OP_PAKE1, bad_point, sizeof(bad_point)));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_PAKE2);
    CHECK_INT_EQ(buf[1], GB_ASSOC_PARAM_INVALID);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.failed_attempts, 0);
    CHECK(snapshot.window_open);

    /* Wrong Pake3 confirmation increments failed attempts. */
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0x90 + i);
    CHECK(harness_send_pbkdf(&h, 0x03u, 0, init_random, req_data,
                             buf, sizeof(buf), &len));
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
    CHECK_INT_EQ(len, 87);
    uint8_t pake_status = harness_complete_pake(&h, req_data, buf, len,
                                                config.static_passcode,
                                                config.pake_salt, config.pake_salt_len,
                                                config.pake_iterations, true, NULL);
    CHECK_INT_EQ(pake_status, GB_ASSOC_PAKE_CONFIRM_FAILED);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.failed_attempts, 1);
    CHECK(snapshot.window_open);

    /* Valid PAKE, then AttestReq without configured credentials. */
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0xA0 + i);
    CHECK(harness_send_pbkdf(&h, 0x03u, 0, init_random, req_data,
                             buf, sizeof(buf), &len));
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
    pake_result pake;
    memset(&pake, 0, sizeof(pake));
    pake_status = harness_complete_pake(&h, req_data, buf, len,
                                        config.static_passcode,
                                        config.pake_salt, config.pake_salt_len,
                                        config.pake_iterations, false, &pake);
    CHECK_INT_EQ(pake_status, GB_ASSOC_SUCCESS);

    uint8_t nonce[16];
    for (size_t i = 0; i < sizeof(nonce); i++) nonce[i] = (uint8_t)(0x30 + i);
    uint8_t attest_plain[17];
    memcpy(attest_plain, nonce, 16);
    attest_plain[16] = 0x00;
    static const uint8_t nonce_req[12] = { 0x41, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t sealed[25];
    size_t sealed_len = 0;
    CHECK(gb_aes_ccm_seal(pake.i2r, nonce_req, 12, NULL, 0, attest_plain,
                          sizeof(attest_plain), 8, sealed, &sealed_len));
    CHECK_INT_EQ(sealed_len, 25);
    CHECK(client_send_plain(&h, GB_OP_ATTEST_REQ, sealed, sealed_len));
    CHECK(client_pop_plain(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_ATTEST_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_CERT_NOT_FOUND);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.failed_attempts, 1);
    CHECK(snapshot.window_open);

    /* Second wrong Pake3 reaches the attempt limit and closes the window. */
    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0xB0 + i);
    CHECK(harness_send_pbkdf(&h, 0x03u, 0, init_random, req_data,
                             buf, sizeof(buf), &len));
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_SUCCESS);
    pake_status = harness_complete_pake(&h, req_data, buf, len,
                                        config.static_passcode,
                                        config.pake_salt, config.pake_salt_len,
                                        config.pake_iterations, true, NULL);
    CHECK_INT_EQ(pake_status, GB_ASSOC_PAKE_CONFIRM_FAILED);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.failed_attempts, 2);
    CHECK(!snapshot.window_open);

    for (size_t i = 0; i < sizeof(init_random); i++) init_random[i] = (uint8_t)(0xC0 + i);
    CHECK(harness_send_pbkdf(&h, 0x03u, 0, init_random, NULL,
                             buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_PBKDF_PARAM_RSP);
    CHECK_INT_EQ(buf[1], GB_ASSOC_WINDOW_CLOSED);

    harness_free(&h);
    GbProduct_Delete(product);
}


/* ------------------------------------------------------------------ */
/* BLE provisioning (Part 1 §7.1.5 / §8.10) integration test           */
/* ------------------------------------------------------------------ */

typedef struct netconfig_capture {
    int calls;
    char ssid[GB_NETCONFIG_SSID_MAX + 1];
    char password[GB_NETCONFIG_PASSWORD_MAX + 1];
    bool has_country;
    char country[3];
    bool has_bssid;
    uint8_t bssid[6];
    bool has_channel;
    uint16_t channel;
    size_t vendor_len;
    uint8_t vendor[96];
    uint8_t result;
} netconfig_capture;

static uint8_t capture_netconfig(void *user, const gb_peer *from,
                                 const gb_netconfig_request *request)
{
    netconfig_capture *capture = (netconfig_capture *)user;
    capture->calls++;
    CHECK(from->bearer == GB_PEER_BEARER_BLE);
    strncpy(capture->ssid, request->ssid, sizeof(capture->ssid) - 1);
    strncpy(capture->password, request->password, sizeof(capture->password) - 1);
    capture->has_country = request->has_country;
    memcpy(capture->country, request->country, sizeof(capture->country));
    capture->has_bssid = request->has_bssid;
    memcpy(capture->bssid, request->bssid, 6);
    capture->has_channel = request->has_channel;
    capture->channel = request->channel;
    capture->vendor_len = request->vendor_data_len;
    if (request->vendor_data_len <= sizeof(capture->vendor) &&
        request->vendor_data_len > 0) {
        memcpy(capture->vendor, request->vendor_data, request->vendor_data_len);
    }
    return capture->result;
}

static bool append_tlv8_byte(gb_buf *out, uint8_t tag, const uint8_t *data, size_t len)
{
    if (len > 255) return false;
    return gb_buf_append_byte(out, tag) && gb_buf_append_byte(out, (uint8_t)len) &&
           (len == 0 || gb_buf_append(out, data, len));
}

/* Associates over BLE plain transport (PBKDF -> PAKE -> ProvisionConfig).
 * Returns the provisioned LTK and LTK_ID. */
static bool ble_provision_acl(harness *h, const gb_server_config *config,
                              uint8_t ltk[16], uint8_t ltk_id[4])
{
    uint8_t buf[1024];
    size_t len = 0;
    uint8_t init_random[32];
    for (size_t i = 0; i < sizeof(init_random); i++)
        init_random[i] = (uint8_t)(0x80 + i);
    uint8_t req_data[35];
    if (!harness_send_pbkdf(h, 0x03u, 0, init_random, req_data, buf, sizeof(buf), &len))
        return false;
    if (len != 1 + 1 + 32 + 32 + 4 + 1 + 16) return false;
    if (buf[0] != GB_OP_PBKDF_PARAM_RSP || buf[1] != GB_ASSOC_SUCCESS) return false;
    uint32_t iterations = read_u32_le(buf + 66);
    uint8_t salt_len = buf[70];
    pake_result pake;
    memset(&pake, 0, sizeof(pake));
    if (harness_complete_pake(h, req_data, buf, len, config->static_passcode,
                              config->pake_salt, salt_len, iterations, false,
                              &pake) != GB_ASSOC_SUCCESS)
        return false;
    uint8_t provision_km[32];
    static const uint8_t provision_info[] = "provision";
    gb_hkdf_sha256(pake.kae + 16, 16, pake.kae, 32,
                   provision_info, sizeof(provision_info) - 1,
                   provision_km, sizeof(provision_km));
    uint8_t sk[16];
    memcpy(ltk, provision_km, 16);
    memcpy(sk, provision_km + 16, 16);

    uint8_t unit_id[11];
    for (size_t i = 0; i < sizeof(unit_id); i++) unit_id[i] = (uint8_t)(0xB1 + i);
    static const char unit_name_text[] = "BleLamp";
    uint32_t utc = TEST_UTC_PROVISION + 10u;
    uint8_t utc_bytes[4] = {
        (uint8_t)(utc & 0xFFu), (uint8_t)((utc >> 8) & 0xFFu),
        (uint8_t)((utc >> 16) & 0xFFu), (uint8_t)((utc >> 24) & 0xFFu)
    };
    gb_tlv_list tlvs;
    gb_tlv_list_init(&tlvs);
    bool ok = gb_tlv_list_add(&tlvs, 0x00, config->did, 11) &&
              gb_tlv_list_add(&tlvs, 0x01, utc_bytes, 4) &&
              gb_tlv_list_add(&tlvs, 0x02, unit_id, 11) &&
              gb_tlv_list_add(&tlvs, 0x03, (const uint8_t *)unit_name_text,
                              strlen(unit_name_text));
    gb_buf plain;
    gb_buf_init(&plain);
    ok = ok && gb_tlv8_encode(&tlvs, &plain);
    gb_tlv_list_free(&tlvs);
    static const uint8_t nonce_prov[12] = { 0x43, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t sealed[256];
    size_t sealed_len = 0;
    ok = ok && gb_aes_ccm_seal(sk, nonce_prov, 12, NULL, 0, plain.data, plain.len,
                               8, sealed, &sealed_len);
    gb_buf_free(&plain);
    if (!ok) return false;
    if (!client_send_plain(h, GB_OP_PROVISION_CONFIG, sealed, sealed_len)) return false;
    if (!client_pop_plain(h, buf, sizeof(buf), &len)) return false;
    if (buf[0] != GB_OP_PROVISION_RESULT || len < 2 || buf[1] != GB_ASSOC_SUCCESS)
        return false;
    uint8_t ltk_digest[32];
    gb_sha256(ltk, 16, ltk_digest);
    memcpy(ltk_id, ltk_digest, 4);
    return true;
}

static bool build_netconfig_tlv(gb_buf *out, const char *ssid, const char *password,
                                const uint8_t *vendor, size_t vendor_len)
{
    gb_buf_init(out);
    static const uint8_t country[2] = { 'C', 'N' };
    static const uint8_t bssid[6] = { 0x02, 0x11, 0x22, 0x33, 0x44, 0x55 };
    static const uint8_t channel[2] = { 0x06, 0x00 };
    return append_tlv8_byte(out, 0x01, (const uint8_t *)ssid, strlen(ssid)) &&
           append_tlv8_byte(out, 0x02, (const uint8_t *)password, strlen(password)) &&
           append_tlv8_byte(out, 0x03, country, sizeof(country)) &&
           append_tlv8_byte(out, 0x04, bssid, sizeof(bssid)) &&
           append_tlv8_byte(out, 0x05, channel, sizeof(channel)) &&
           (!vendor || append_tlv8_byte(out, 0x0F, vendor, vendor_len));
}

static bool send_netconfig(harness *h, const gb_buf *tlv, uint8_t rsp[2])
{
    uint8_t buf[64];
    size_t len = 0;
    if (!client_session_send(h, GB_OP_NETCONFIG_REQ, tlv->data, tlv->len))
        return false;
    if (!client_pop_encrypted(h, buf, sizeof(buf), &len)) return false;
    if (len != 3 || buf[0] != GB_OP_NETCONFIG_RSP) return false;
    rsp[0] = buf[1];
    rsp[1] = buf[2];
    return true;
}

static void test_ble_netconfig(void)
{
    GbProduct *product = make_test_product();
    CHECK(product != NULL);
    if (!product) return;

    gb_server_config config;
    make_test_config(&config, product);
    config.netconfig_status_report = true;
    gb_reliable_config transport_config;
    gb_reliable_config_default(&transport_config);
    transport_config.mss = 16; /* ATT_MTU 23 -> MSS 16 */

    harness h;
    CHECK(harness_init(&h, product, &config, &transport_config));
    h.ble = true;
    h.ble_handle = 5;
    h.ble_att_mtu = 23;
    gb_peer_set_ble(&h.peer, 5);

    netconfig_capture capture;
    memset(&capture, 0, sizeof(capture));
    gb_server_set_netconfig_callback(h.server, capture_netconfig, &capture);

    CHECK(harness_sync(&h));
    CHECK(h.has_send_peer);
    CHECK_INT_EQ(h.last_send_peer.bearer, GB_PEER_BEARER_BLE);
    CHECK_INT_EQ(h.last_send_peer.handle, 5);

    uint8_t ltk[16];
    uint8_t ltk_id[4];
    CHECK(ble_provision_acl(&h, &config, ltk, ltk_id));
    CHECK_INT_EQ(gb_server_acl_count(h.server), 1);

    CHECK(establish_session(&h, ltk, ltk_id, 0x2222u, TEST_UTC_SESSION));
    gb_server_snapshot snapshot;
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.session_count, 1);

    /* Encrypted request over BLE uses a 4-byte MIC and survives MSS 16 fragmentation. */
    uint8_t buf[1024];
    size_t len = 0;
    CHECK(client_session_send(&h, GB_OP_PRODUCT_INFO_REQ, NULL, 0));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK(len >= 2);
    CHECK_INT_EQ(buf[0], GB_OP_PRODUCT_INFO_RSP);

    /* Full NetConfigReq with every TLV, including 60-byte vendor data. */
    uint8_t vendor[60];
    for (size_t i = 0; i < sizeof(vendor); i++) vendor[i] = (uint8_t)i;
    gb_buf tlv;
    CHECK(build_netconfig_tlv(&tlv, "TestWifi", "password123", vendor, sizeof(vendor)));
    capture.result = GB_NETCONFIG_SUCCESS;
    uint8_t rsp[2] = { 0xFF, 0xFF };
    CHECK(send_netconfig(&h, &tlv, rsp));
    CHECK_INT_EQ(rsp[0], GB_NETCONFIG_SUCCESS);
    CHECK_INT_EQ(rsp[1], 1);
    CHECK_INT_EQ(capture.calls, 1);
    CHECK_STR_EQ(capture.ssid, "TestWifi");
    CHECK_STR_EQ(capture.password, "password123");
    CHECK(capture.has_country);
    CHECK_STR_EQ(capture.country, "CN");
    CHECK(capture.has_bssid);
    static const uint8_t expected_bssid[6] = { 0x02, 0x11, 0x22, 0x33, 0x44, 0x55 };
    CHECK_BYTES_EQ(capture.bssid, expected_bssid, 6);
    CHECK(capture.has_channel);
    CHECK_INT_EQ(capture.channel, 6);
    CHECK_INT_EQ(capture.vendor_len, sizeof(vendor));
    if (capture.vendor_len == sizeof(vendor))
        CHECK_BYTES_EQ(capture.vendor, vendor, sizeof(vendor));
    gb_buf_free(&tlv);

    /* NetConfigResult (0x51) is encrypted with the 4-byte MIC session cipher. */
    uint64_t now = gb_platform_monotonic_ms();
    CHECK(gb_server_report_netconfig_result(h.server, GB_NETCONFIG_SUCCESS));
    CHECK(harness_pump(&h, now));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_NETCONFIG_RESULT);
    CHECK_INT_EQ(buf[1], GB_NETCONFIG_SUCCESS);
    CHECK(gb_server_report_netconfig_result(h.server,
                                            GB_NETCONFIG_ERR_ASSOC_AUTH_FAIL));
    now = gb_platform_monotonic_ms();
    CHECK(harness_pump(&h, now));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 2);
    CHECK_INT_EQ(buf[0], GB_OP_NETCONFIG_RESULT);
    CHECK_INT_EQ(buf[1], GB_NETCONFIG_ERR_ASSOC_AUTH_FAIL);

    /* Callback error is echoed in NetConfigResp with StatusReport=0. */
    CHECK(build_netconfig_tlv(&tlv, "TestWifi", "password123", NULL, 0));
    capture.result = GB_NETCONFIG_ERR_SCAN_NAME_NOT_FOUND;
    CHECK(send_netconfig(&h, &tlv, rsp));
    CHECK_INT_EQ(rsp[0], GB_NETCONFIG_ERR_SCAN_NAME_NOT_FOUND);
    CHECK_INT_EQ(rsp[1], 0);
    CHECK_INT_EQ(capture.calls, 2);

    /* Invalid TLVs (missing password, truncated, duplicate SSID) -> 11 + 0. */
    gb_buf free_tlv;
    gb_buf_init(&free_tlv);
    CHECK(append_tlv8_byte(&free_tlv, 0x01, (const uint8_t *)"TestWifi", 8));
    CHECK(send_netconfig(&h, &free_tlv, rsp));
    CHECK_INT_EQ(rsp[0], GB_NETCONFIG_ERR_BAND_UNSUPPORTED);
    CHECK_INT_EQ(rsp[1], 0);
    CHECK_INT_EQ(capture.calls, 2);
    uint8_t truncated[4] = { 0x01, 0x08, 'a', 'b' };
    CHECK(client_session_send(&h, GB_OP_NETCONFIG_REQ, truncated, sizeof(truncated)));
    CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
    CHECK_INT_EQ(len, 3);
    CHECK_INT_EQ(buf[0], GB_OP_NETCONFIG_RSP);
    CHECK_INT_EQ(buf[1], GB_NETCONFIG_ERR_BAND_UNSUPPORTED);
    CHECK_INT_EQ(buf[2], 0);
    gb_buf_free(&free_tlv);

    /* Disconnect releases the BLE peer/session; result reporting then fails. */
    gb_server_ble_disconnected(h.server, h.ble_handle);
    gb_server_snapshot_get(h.server, gb_platform_monotonic_ms(), &snapshot);
    CHECK_INT_EQ(snapshot.session_count, 0);
    CHECK(!gb_server_report_netconfig_result(h.server, GB_NETCONFIG_SUCCESS));

    harness_free(&h);

    /* StatusReport=0 configuration, plus non-ALL permission rejection. */
    gb_server_config quiet_config;
    make_test_config(&quiet_config, product);
    quiet_config.netconfig_status_report = false;
    harness h2;
    CHECK(harness_init(&h2, product, &quiet_config, NULL));
    h2.ble = true;
    h2.ble_handle = 7;
    h2.ble_att_mtu = 23;
    gb_peer_set_ble(&h2.peer, 7);
    memset(&capture, 0, sizeof(capture));
    gb_server_set_netconfig_callback(h2.server, capture_netconfig, &capture);
    CHECK(harness_sync(&h2));

    /* Direct ACL installation: one READ-only record and one ALL record. */
    gb_acl_record records[2];
    memset(records, 0, sizeof(records));
    uint8_t read_ltk[16];
    uint8_t all_ltk[16];
    for (size_t i = 0; i < 16; i++) {
        read_ltk[i] = (uint8_t)(0x40 + i);
        all_ltk[i] = (uint8_t)(0x60 + i);
    }
    uint8_t read_digest[32];
    uint8_t all_digest[32];
    gb_sha256(read_ltk, 16, read_digest);
    gb_sha256(all_ltk, 16, all_digest);
    memcpy(records[0].ltk, read_ltk, 16);
    memcpy(records[0].ltk_id, read_digest, 4);
    memcpy(records[0].cfg_ltk_id, read_digest, 4);
    records[0].permission = GB_ACL_PERMISSION_READ;
    memcpy(records[1].ltk, all_ltk, 16);
    memcpy(records[1].ltk_id, all_digest, 4);
    memcpy(records[1].cfg_ltk_id, all_digest, 4);
    records[1].permission = GB_ACL_PERMISSION_ALL;
    CHECK(gb_server_set_acl(h2.server, records, 2));

    CHECK(establish_session(&h2, read_ltk, records[0].ltk_id, 0x3333u, TEST_UTC_SESSION));
    CHECK(build_netconfig_tlv(&tlv, "QuietWifi", "password123", NULL, 0));
    CHECK(send_netconfig(&h2, &tlv, rsp));
    CHECK_INT_EQ(rsp[0], GB_NETCONFIG_ERR_BAND_UNSUPPORTED);
    CHECK_INT_EQ(rsp[1], 0);
    CHECK_INT_EQ(capture.calls, 0);
    gb_buf_free(&tlv);

    CHECK(establish_session(&h2, all_ltk, records[1].ltk_id, 0x4444u, TEST_UTC_SESSION));
    CHECK(build_netconfig_tlv(&tlv, "QuietWifi", "password123", NULL, 0));
    capture.result = GB_NETCONFIG_SUCCESS;
    CHECK(send_netconfig(&h2, &tlv, rsp));
    CHECK_INT_EQ(rsp[0], GB_NETCONFIG_SUCCESS);
    CHECK_INT_EQ(rsp[1], 0);
    CHECK_INT_EQ(capture.calls, 1);
    gb_buf_free(&tlv);
    harness_free(&h2);

    /* IP bearer peers are rejected for NetConfigReq. */
    gb_server_config ip_config;
    make_test_config(&ip_config, product);
    ip_config.netconfig_status_report = true;
    harness h3;
    CHECK(harness_init(&h3, product, &ip_config, NULL));
    memset(&capture, 0, sizeof(capture));
    gb_server_set_netconfig_callback(h3.server, capture_netconfig, &capture);
    CHECK(harness_sync(&h3));
    CHECK(gb_server_set_acl(h3.server, &records[1], 1));
    CHECK(establish_session(&h3, all_ltk, records[1].ltk_id, 0x5555u, TEST_UTC_SESSION));
    CHECK(build_netconfig_tlv(&tlv, "IpWifi", "password123", NULL, 0));
    capture.result = GB_NETCONFIG_SUCCESS;
    CHECK(send_netconfig(&h3, &tlv, rsp));
    CHECK_INT_EQ(rsp[0], GB_NETCONFIG_ERR_BAND_UNSUPPORTED);
    CHECK_INT_EQ(rsp[1], 0);
    CHECK_INT_EQ(capture.calls, 0);
    CHECK(!gb_server_report_netconfig_result(h3.server, GB_NETCONFIG_SUCCESS));
    gb_buf_free(&tlv);
    harness_free(&h3);

    /* Default configuration leaves NetConfigResult reporting off. */
    gb_server_config defaults;
    gb_server_config_init(&defaults);
    CHECK(!defaults.netconfig_status_report);

    GbProduct_Delete(product);
}


/* ------------------------------------------------------------------ */
/* OTA (IF-12) helpers and tests                                       */
/* ------------------------------------------------------------------ */

typedef struct ota_capture {
    int version_calls;
    int upgrade_calls;
    int status_calls;
    int available_calls;
    uint8_t last_available_ret;
    uint8_t upgrade_ret;
    uint8_t ready;
    uint32_t delay;
    char reason[64];
    bool has_last_request;
    gb_ota_upgrade_request last_request;
    uint32_t last_job_id;
    bool use_status_callback;
    bool status_available;
    gb_ota_status status;
    bool version_supported;
} ota_capture;

static bool capture_ota_version(void *user, char *out, size_t out_cap)
{
    ota_capture *c = (ota_capture *)user;
    c->version_calls++;
    if (!c->version_supported) return false;
    const char *version = "1.0.0";
    size_t len = strlen(version);
    if (len + 1 > out_cap) return false;
    memcpy(out, version, len + 1);
    return true;
}

static uint8_t capture_ota_upgrade(void *user, uint32_t job_id,
                                   const gb_ota_upgrade_request *request,
                                   gb_ota_upgrade_decision *decision)
{
    ota_capture *c = (ota_capture *)user;
    c->upgrade_calls++;
    c->last_job_id = job_id;
    c->last_request = *request;
    c->has_last_request = true;
    decision->upgrade_ready = c->ready;
    decision->delay_seconds = c->delay;
    strncpy(decision->reason, c->reason, sizeof(decision->reason) - 1);
    return c->upgrade_ret;
}

static bool capture_ota_status(void *user, gb_ota_status *status)
{
    ota_capture *c = (ota_capture *)user;
    c->status_calls++;
    if (!c->use_status_callback) return false;
    if (!c->status_available) return false;
    *status = c->status;
    return true;
}

static void capture_ota_available_result(void *user, uint8_t ret_code)
{
    ota_capture *c = (ota_capture *)user;
    c->available_calls++;
    c->last_available_ret = ret_code;
}

static bool ota_decode_tlvs(const uint8_t *data, size_t len, gb_tlv_list *list)
{
    gb_tlv_list_init(list);
    return gb_tlv8_decode(data, len, list);
}

static const gb_tlv_item *ota_tlv(const gb_tlv_list *list, uint8_t tag)
{
    for (size_t i = 0; i < list->count; i++) {
        if (list->items[i].tag == tag) return &list->items[i];
    }
    return NULL;
}

static bool install_two_acl(harness *h, gb_acl_record records[2])
{
    memset(records, 0, sizeof(gb_acl_record) * 2);
    uint8_t read_ltk[16];
    uint8_t all_ltk[16];
    for (size_t i = 0; i < 16; i++) {
        read_ltk[i] = (uint8_t)(0x40 + i);
        all_ltk[i] = (uint8_t)(0x60 + i);
    }
    uint8_t read_digest[32];
    uint8_t all_digest[32];
    gb_sha256(read_ltk, 16, read_digest);
    gb_sha256(all_ltk, 16, all_digest);
    memcpy(records[0].ltk, read_ltk, 16);
    memcpy(records[0].ltk_id, read_digest, 4);
    memcpy(records[0].cfg_ltk_id, read_digest, 4);
    records[0].permission = GB_ACL_PERMISSION_READ;
    memcpy(records[1].ltk, all_ltk, 16);
    memcpy(records[1].ltk_id, all_digest, 4);
    memcpy(records[1].cfg_ltk_id, all_digest, 4);
    records[1].permission = GB_ACL_PERMISSION_ALL;
    return gb_server_set_acl(h->server, records, 2);
}

static void test_ota(void)
{
    GbProduct *product = make_test_product();
    CHECK(product != NULL);
    if (!product) return;

    gb_server_config config;
    make_test_config(&config, product);
    harness h;
    CHECK(harness_init(&h, product, &config, NULL));
    ota_capture cap;
    memset(&cap, 0, sizeof(cap));
    cap.ready = GB_OTA_READY_NOW;
    cap.version_supported = true;
    gb_server_ota_ops ops;
    memset(&ops, 0, sizeof(ops));
    ops.get_current_version = capture_ota_version;
    ops.upgrade_request = capture_ota_upgrade;
    ops.query_status = capture_ota_status;
    ops.available_result = capture_ota_available_result;
    gb_server_set_ota_callbacks(h.server, &ops, &cap);

    CHECK(harness_sync(&h));
    gb_acl_record records[2];
    CHECK(install_two_acl(&h, records));
    CHECK(establish_session(&h, records[1].ltk, records[1].ltk_id, 0x6001u,
                            TEST_UTC_SESSION));

    uint8_t buf[512];
    size_t len = 0;

    /* 0x64 current version. */
    {
        uint8_t txid = 0x11;
        CHECK(client_session_send(&h, GB_OP_OTA_VERSION_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 4);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_VERSION_RSP);
        CHECK_INT_EQ(buf[1], txid);
        CHECK_INT_EQ(buf[2], GB_OTA_SUCCESS);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 3, len - 3, &tlvs));
        const gb_tlv_item *v = ota_tlv(&tlvs, 0x01);
        CHECK(v != NULL && v->length == 5);
        if (v && v->length == 5) CHECK(memcmp(v->value, "1.0.0", 5) == 0);
        gb_tlv_list_free(&tlvs);
        CHECK_INT_EQ(cap.version_calls, 1);
    }

    /* 0x64 unsupported when no version callback yields a value -> 37. */
    cap.version_supported = false;
    {
        uint8_t txid = 0x12;
        CHECK(client_session_send(&h, GB_OP_OTA_VERSION_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_VERSION_RSP);
        CHECK_INT_EQ(buf[1], txid);
        CHECK_INT_EQ(buf[2], GB_OTA_ERR_NOT_SUPPORTED);
    }
    cap.version_supported = true;

    /* 0x6D before any task -> RetCode 19 + DeviceID + Progress 0. */
    {
        uint8_t txid = 0x21;
        CHECK(client_session_send(&h, GB_OP_OTA_STATUS_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 1 + 1 + 1 + 11 + 1);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_STATUS_RSP);
        CHECK_INT_EQ(buf[1], txid);
        CHECK_INT_EQ(buf[2], GB_OTA_ERR_JOB_NOT_FOUND);
        CHECK_BYTES_EQ(buf + 3, config.did, 11);
        CHECK_INT_EQ(buf[14], 0);
    }

    /* 0x66 malformed TLV / unknown hash algorithm / non-HTTPS URL -> error. */
    {
        gb_buf req;
        gb_buf_init(&req);
        uint8_t txid = 0x31;
        CHECK(gb_buf_append_byte(&req, txid));
        CHECK(append_tlv8_byte(&req, 0x01, (const uint8_t *)"\x01\x02", 2)); /* Size len!=4 */
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, req.data, req.len));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[0] == GB_OP_OTA_UPGRADE_RSP && buf[1] == txid &&
              buf[2] == GB_OTA_ERR_MISSING_PARAM);
        gb_buf_free(&req);
        CHECK_INT_EQ(cap.upgrade_calls, 0);

        gb_buf_init(&req);
        CHECK(gb_buf_append_byte(&req, txid));
        uint8_t alg = 3;
        CHECK(append_tlv8_byte(&req, 0x03, &alg, 1));
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, req.data, req.len));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[2] == GB_OTA_ERR_NOT_SUPPORTED);
        gb_buf_free(&req);

        gb_buf_init(&req);
        CHECK(gb_buf_append_byte(&req, txid));
        const char *http = "http://example.com/fw.bin";
        CHECK(append_tlv8_byte(&req, 0x06, (const uint8_t *)http, strlen(http)));
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, req.data, req.len));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[2] == GB_OTA_ERR_MISSING_PARAM);
        gb_buf_free(&req);

        /* Truncated TLV body. */
        uint8_t truncated[4] = { txid, 0x01, 0x04, 0xAA };
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, truncated,
                                  sizeof(truncated)));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[2] == GB_OTA_ERR_MISSING_PARAM);
        CHECK_INT_EQ(cap.upgrade_calls, 0);
    }

    /* 0x66 rejected by callback -> RetCode only. */
    {
        cap.upgrade_ret = GB_OTA_ERR_IN_PROGRESS;
        cap.reason[0] = '\0';
        gb_buf req;
        gb_buf_init(&req);
        uint8_t txid = 0x32;
        CHECK(gb_buf_append_byte(&req, txid));
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, req.data, req.len));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[0] == GB_OP_OTA_UPGRADE_RSP &&
              buf[1] == txid && buf[2] == GB_OTA_ERR_IN_PROGRESS);
        CHECK_INT_EQ(cap.upgrade_calls, 1);
        gb_buf_free(&req);
        cap.upgrade_ret = GB_OTA_SUCCESS;
    }

    /* 0x66 with every field, callback accepts immediately (Ready=1). */
    uint32_t accepted_job_id = 0;
    {
        const char *url = "https://product.openxiot.cn/fw/2.0.0.bin";
        const char *note = "Bug fixes";
        uint8_t hash[32];
        for (size_t i = 0; i < sizeof(hash); i++) hash[i] = (uint8_t)(0xA0 + i);
        uint8_t size_bytes[4] = { 0x00, 0x00, 0x10, 0x00 };
        uint8_t alg = GB_OTA_HASH_ALG_SHA256;
        uint8_t extend[2] = { 0xDE, 0xAD };
        gb_buf req;
        gb_buf_init(&req);
        uint8_t txid = 0x33;
        cap.ready = GB_OTA_READY_NOW;
        cap.reason[0] = '\0';
        CHECK(gb_buf_append_byte(&req, txid));
        CHECK(append_tlv8_byte(&req, 0x01, size_bytes, 4));
        CHECK(append_tlv8_byte(&req, 0x02, hash, 32));
        CHECK(append_tlv8_byte(&req, 0x03, &alg, 1));
        CHECK(append_tlv8_byte(&req, 0x04, (const uint8_t *)"1.0.0", 5));
        CHECK(append_tlv8_byte(&req, 0x05, (const uint8_t *)"2.0.0", 5));
        CHECK(append_tlv8_byte(&req, 0x06, (const uint8_t *)url, strlen(url)));
        CHECK(append_tlv8_byte(&req, 0x07, (const uint8_t *)note, strlen(note)));
        CHECK(append_tlv8_byte(&req, 0x08, extend, sizeof(extend)));
        /* Unknown tags are ignored. */
        CHECK(append_tlv8_byte(&req, 0x7F, extend, 1));
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, req.data, req.len));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 3);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_UPGRADE_RSP);
        CHECK_INT_EQ(buf[1], txid);
        CHECK_INT_EQ(buf[2], GB_OTA_SUCCESS);
        CHECK(cap.has_last_request);
        CHECK(cap.last_request.has_size && cap.last_request.size == 0x00100000u);
        CHECK(cap.last_request.has_hash && cap.last_request.hash_len == 32);
        CHECK(memcmp(cap.last_request.hash, hash, 32) == 0);
        CHECK(cap.last_request.has_hash_alg &&
              cap.last_request.hash_alg == GB_OTA_HASH_ALG_SHA256);
        CHECK_STR_EQ(cap.last_request.current_version, "1.0.0");
        CHECK_STR_EQ(cap.last_request.new_version, "2.0.0");
        CHECK_STR_EQ(cap.last_request.url, url);
        CHECK_STR_EQ(cap.last_request.release_note, note);
        CHECK(cap.last_request.has_extend && cap.last_request.extend_len == 2);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 3, len - 3, &tlvs));
        const gb_tlv_item *ready = ota_tlv(&tlvs, 0x01);
        CHECK(ready != NULL && ready->length == 1 && ready->value[0] == GB_OTA_READY_NOW);
        const gb_tlv_item *job = ota_tlv(&tlvs, 0x02);
        CHECK(job != NULL && job->length == 4);
        if (job && job->length == 4)
            CHECK_INT_EQ(read_u32_le(job->value), cap.last_job_id);
        CHECK(cap.last_job_id != 0);
        CHECK(ota_tlv(&tlvs, 0x03) == NULL);
        gb_tlv_list_free(&tlvs);
        gb_buf_free(&req);
        gb_ota_status status;
        memset(&status, 0, sizeof(status));
        CHECK(gb_server_ota_get_status(h.server, &status));
        CHECK(status.has_task && status.job_id == cap.last_job_id);
        accepted_job_id = status.job_id;
        CHECK_STR_EQ(status.new_version, "2.0.0");
        CHECK_INT_EQ(status.progress, 0);
    }

    /* 0x66 accepted with delay (Ready=2) -> delay TLV, no task stored. */
    {
        gb_buf req;
        gb_buf_init(&req);
        uint8_t txid = 0x34;
        cap.ready = GB_OTA_READY_DELAY;
        cap.delay = 30;
        strcpy(cap.reason, "night window");
        CHECK(gb_buf_append_byte(&req, txid));
        CHECK(append_tlv8_byte(&req, 0x05, (const uint8_t *)"3.0.0", 5));
        CHECK(client_session_send(&h, GB_OP_OTA_UPGRADE_REQ, req.data, req.len));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 3 && buf[2] == GB_OTA_SUCCESS);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 3, len - 3, &tlvs));
        const gb_tlv_item *ready = ota_tlv(&tlvs, 0x01);
        CHECK(ready != NULL && ready->length == 1 &&
              ready->value[0] == GB_OTA_READY_DELAY);
        const gb_tlv_item *delay = ota_tlv(&tlvs, 0x03);
        CHECK(delay != NULL && delay->length == 4 && read_u32_le(delay->value) == 30);
        const gb_tlv_item *reason = ota_tlv(&tlvs, 0x04);
        CHECK(reason != NULL && reason->length == strlen("night window") &&
              memcmp(reason->value, "night window", reason->length) == 0);
        CHECK(ota_tlv(&tlvs, 0x02) == NULL);
        gb_tlv_list_free(&tlvs);
        gb_buf_free(&req);
        cap.ready = GB_OTA_READY_NOW;
        cap.reason[0] = '\0';
        /* Server task state unchanged (still job from previous accepted upgrade). */
        gb_ota_status status;
        CHECK(gb_server_ota_get_status(h.server, &status));
        CHECK_STR_EQ(status.new_version, "2.0.0");
    }

    /* 0x68 / 0x6A are path B/C only -> 37 with DeviceID echoed. */
    {
        uint8_t txid = 0x41;
        CHECK(client_session_send(&h, GB_OP_OTA_START_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 1 + 1 + 1 + 11 + 1);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_START_RSP);
        CHECK_INT_EQ(buf[1], txid);
        CHECK_INT_EQ(buf[2], GB_OTA_ERR_NOT_SUPPORTED);
        CHECK_BYTES_EQ(buf + 3, config.did, 11);
        CHECK_INT_EQ(buf[14], 1);

        uint8_t tx = 0x42;
        CHECK(client_session_send(&h, GB_OP_OTA_TRANSFER_REQ, &tx, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 1 + 1 + 1 + 11 + 4 + 4);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_TRANSFER_RSP);
        CHECK_INT_EQ(buf[1], tx);
        CHECK_INT_EQ(buf[2], GB_OTA_ERR_NOT_SUPPORTED);
        CHECK_BYTES_EQ(buf + 3, config.did, 11);
        CHECK_INT_EQ(read_u32_le(buf + 14), 0);
        CHECK_INT_EQ(read_u32_le(buf + 18), 0);
    }

    /* 0x6C progress reports. */
    {
        CHECK(gb_server_ota_report_progress(h.server, 42));
        CHECK(harness_pump(&h, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 3);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_PROGRESS_REPORT);
        CHECK_INT_EQ(buf[1], 42);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 2, len - 2, &tlvs));
        CHECK(ota_tlv(&tlvs, 0x01) == NULL);
        const gb_tlv_item *job = ota_tlv(&tlvs, 0x02);
        CHECK(job != NULL && job->length == 4 &&
              read_u32_le(job->value) == accepted_job_id);
        gb_tlv_list_free(&tlvs);

        /* Clamped to 100. */
        CHECK(gb_server_ota_report_progress(h.server, 120));
        CHECK(harness_pump(&h, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK_INT_EQ(buf[0], GB_OP_OTA_PROGRESS_REPORT);
        CHECK_INT_EQ(buf[1], 100);
    }

    /* 0x6C final failure result. */
    {
        CHECK(gb_server_ota_report_result(h.server, false, GB_OTA_ERR_HASH_MISMATCH,
                                          NULL));
        CHECK(harness_pump(&h, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 3);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_PROGRESS_REPORT);
        CHECK_INT_EQ(buf[1], 100);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 2, len - 2, &tlvs));
        const gb_tlv_item *st = ota_tlv(&tlvs, 0x01);
        CHECK(st != NULL && st->length == 1 && st->value[0] == GB_OTA_STATUS_FAILED);
        const gb_tlv_item *err = ota_tlv(&tlvs, 0x03);
        CHECK(err != NULL && err->length == 2 &&
              read_u16_le(err->value) == GB_OTA_ERR_HASH_MISMATCH);
        CHECK(ota_tlv(&tlvs, 0x04) == NULL);
        gb_tlv_list_free(&tlvs);
    }

    /* 0x6C final success result includes NewVersion. */
    {
        CHECK(gb_server_ota_report_result(h.server, true, 0, "2.0.0"));
        CHECK(harness_pump(&h, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 3);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_PROGRESS_REPORT);
        CHECK_INT_EQ(buf[1], 100);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 2, len - 2, &tlvs));
        const gb_tlv_item *st = ota_tlv(&tlvs, 0x01);
        CHECK(st != NULL && st->length == 1 && st->value[0] == GB_OTA_STATUS_SUCCESS);
        const gb_tlv_item *ver = ota_tlv(&tlvs, 0x04);
        CHECK(ver != NULL && ver->length == 5 &&
              memcmp(ver->value, "2.0.0", 5) == 0);
        CHECK(ota_tlv(&tlvs, 0x03) == NULL);
        gb_tlv_list_free(&tlvs);
    }

    /* 0x6D after final success (uses query_status callback when available). */
    {
        cap.use_status_callback = true;
        memset(&cap.status, 0, sizeof(cap.status));
        cap.status.has_task = true;
        cap.status.job_id = 0x11223344u;
        strcpy(cap.status.new_version, "2.0.0");
        cap.status.progress = 100;
        cap.status.has_upgrade_status = true;
        cap.status.upgrade_status = GB_OTA_STATUS_SUCCESS;
        cap.status_available = true;
        uint8_t txid = 0x51;
        CHECK(client_session_send(&h, GB_OP_OTA_STATUS_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 16);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_STATUS_RSP);
        CHECK_INT_EQ(buf[1], txid);
        CHECK_INT_EQ(buf[2], GB_OTA_SUCCESS);
        CHECK_BYTES_EQ(buf + 3, config.did, 11);
        CHECK_INT_EQ(buf[14], 100);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 15, len - 15, &tlvs));
        const gb_tlv_item *st = ota_tlv(&tlvs, 0x01);
        CHECK(st != NULL && st->length == 1 && st->value[0] == GB_OTA_STATUS_SUCCESS);
        const gb_tlv_item *job = ota_tlv(&tlvs, 0x02);
        CHECK(job != NULL && job->length == 4 && read_u32_le(job->value) == 0x11223344u);
        const gb_tlv_item *ver = ota_tlv(&tlvs, 0x04);
        CHECK(ver != NULL && ver->length == 5 &&
              memcmp(ver->value, "2.0.0", 5) == 0);
        gb_tlv_list_free(&tlvs);

        /* query_status returns false -> 19, progress 0. */
        cap.status_available = false;
        uint8_t tx2 = 0x52;
        CHECK(client_session_send(&h, GB_OP_OTA_STATUS_REQ, &tx2, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 15 && buf[2] == GB_OTA_ERR_JOB_NOT_FOUND && buf[14] == 0);
        cap.use_status_callback = false;
    }

    /* 0x62/0x63 available report + txid matching. */
    {
        CHECK(gb_server_ota_report_available(h.server, true, "2.1.0", "fixes"));
        CHECK(harness_pump(&h, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 4);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_AVAILABLE_REQ);
        uint8_t txid = buf[1];
        CHECK_INT_EQ(buf[2], 1);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 3, len - 3, &tlvs));
        const gb_tlv_item *ver = ota_tlv(&tlvs, 0x01);
        CHECK(ver != NULL && ver->length == 5 &&
              memcmp(ver->value, "2.1.0", 5) == 0);
        const gb_tlv_item *note = ota_tlv(&tlvs, 0x02);
        CHECK(note != NULL && note->length == 5 &&
              memcmp(note->value, "fixes", 5) == 0);
        gb_tlv_list_free(&tlvs);

        /* Mismatched txid is ignored. */
        uint8_t wrong[2] = { (uint8_t)(txid + 1), GB_OTA_SUCCESS };
        CHECK(client_session_send(&h, GB_OP_OTA_AVAILABLE_RSP, wrong, 2));
        CHECK_INT_EQ(cap.available_calls, 0);
        uint8_t rsp[2] = { txid, GB_OTA_ERR_BUSY };
        CHECK(client_session_send(&h, GB_OP_OTA_AVAILABLE_RSP, rsp, 2));
        CHECK_INT_EQ(cap.available_calls, 1);
        CHECK_INT_EQ(cap.last_available_ret, GB_OTA_ERR_BUSY);

        /* No update variant carries no NewVersion TLV. */
        CHECK(gb_server_ota_report_available(h.server, false, NULL, NULL));
        CHECK(harness_pump(&h, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[0] == GB_OP_OTA_AVAILABLE_REQ && buf[2] == 0);
        /* Invalid version rejected without transmitting. */
        CHECK(!gb_server_ota_report_available(h.server, true, "", NULL));
        CHECK(!client_pop_encrypted(&h, buf, sizeof(buf), &len));
    }

    /* 0x64 and 0x66 permission checks with READ-only session. */
    {
        harness hr;
        CHECK(harness_init(&hr, product, &config, NULL));
        ota_capture rcap;
        memset(&rcap, 0, sizeof(rcap));
        rcap.ready = GB_OTA_READY_NOW;
        rcap.version_supported = true;
        gb_server_ota_ops rops;
        memset(&rops, 0, sizeof(rops));
        rops.get_current_version = capture_ota_version;
        rops.upgrade_request = capture_ota_upgrade;
        gb_server_set_ota_callbacks(hr.server, &rops, &rcap);
        CHECK(harness_sync(&hr));
        gb_acl_record rrecords[2];
        CHECK(install_two_acl(&hr, rrecords));
        CHECK(establish_session(&hr, rrecords[0].ltk, rrecords[0].ltk_id, 0x6002u,
                                TEST_UTC_SESSION));
        uint8_t txid = 0x61;
        CHECK(client_session_send(&hr, GB_OP_OTA_VERSION_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK(len >= 4 && buf[0] == GB_OP_OTA_VERSION_RSP &&
              buf[2] == GB_OTA_SUCCESS);
        /* Read-only cannot send 0x66 / 0x68 / 0x6A -> 15. */
        CHECK(client_session_send(&hr, GB_OP_OTA_UPGRADE_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[0] == GB_OP_OTA_UPGRADE_RSP &&
              buf[2] == GB_OTA_ERR_UNAUTHORIZED);
        CHECK_INT_EQ(rcap.upgrade_calls, 0);
        CHECK(client_session_send(&hr, GB_OP_OTA_START_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK(len == 15 && buf[0] == GB_OP_OTA_START_RSP &&
              buf[2] == GB_OTA_ERR_UNAUTHORIZED);
        CHECK(client_session_send(&hr, GB_OP_OTA_TRANSFER_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK(len == 22 && buf[0] == GB_OP_OTA_TRANSFER_RSP &&
              buf[2] == GB_OTA_ERR_UNAUTHORIZED);
        /* Read-only can query status when a task/final status exists. */
        CHECK(gb_server_ota_report_progress(hr.server, 10));
        CHECK(harness_pump(&hr, gb_platform_monotonic_ms()));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK_INT_EQ(buf[0], GB_OP_OTA_PROGRESS_REPORT);
        gb_ota_status hr_status;
        memset(&hr_status, 0, sizeof(hr_status));
        hr_status.has_task = true;
        hr_status.job_id = 0x22334455u;
        strcpy(hr_status.new_version, "2.0.0");
        hr_status.progress = 10;
        gb_server_ota_set_status(hr.server, &hr_status);
        CHECK(client_session_send(&hr, GB_OP_OTA_STATUS_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK(len >= 21 && buf[0] == GB_OP_OTA_STATUS_RSP &&
              buf[2] == GB_OTA_SUCCESS && buf[14] == 10);
        CHECK_BYTES_EQ(buf + 3, config.did, 11);
        /* Unsupported when no upgrade_request callback is installed. */
        rops.upgrade_request = NULL;
        gb_server_set_ota_callbacks(hr.server, &rops, &rcap);
        CHECK(establish_session(&hr, rrecords[1].ltk, rrecords[1].ltk_id, 0x6003u,
                                TEST_UTC_SESSION));
        CHECK(client_session_send(&hr, GB_OP_OTA_UPGRADE_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&hr, buf, sizeof(buf), &len));
        CHECK(len == 3 && buf[2] == GB_OTA_ERR_NOT_SUPPORTED);
        harness_free(&hr);
    }

    /* Deferred 0x6C delivery when no read session is connected at report time. */
    {
        harness hd;
        CHECK(harness_init(&hd, product, &config, NULL));
        CHECK(harness_sync(&hd));
        ota_capture dcap;
        memset(&dcap, 0, sizeof(dcap));
        dcap.ready = GB_OTA_READY_NOW;
        gb_server_ota_ops dops;
        memset(&dops, 0, sizeof(dops));
        dops.upgrade_request = capture_ota_upgrade;
        gb_server_set_ota_callbacks(hd.server, &dops, &dcap);
        gb_acl_record drecords[2];
        CHECK(install_two_acl(&hd, drecords));
        /* Establish an ALL session then send an upgrade accepted (task state). */
        CHECK(establish_session(&hd, drecords[1].ltk, drecords[1].ltk_id, 0x6004u,
                                TEST_UTC_SESSION));
        CHECK(client_session_send(&hd, GB_OP_OTA_UPGRADE_REQ, (const uint8_t[]){0x71}, 1));
        CHECK(client_pop_encrypted(&hd, buf, sizeof(buf), &len));
        CHECK(len >= 8 && buf[0] == GB_OP_OTA_UPGRADE_RSP && buf[1] == 0x71 &&
              buf[2] == GB_OTA_SUCCESS);
        /* Remove session so reports are deferred. */
        uint8_t close_reason = 0;
        CHECK(client_session_send(&hd, GB_OP_SESSION_CLOSE, &close_reason, 1));
        gb_server_snapshot snapshot;
        gb_server_snapshot_get(hd.server, gb_platform_monotonic_ms(), &snapshot);
        CHECK_INT_EQ(snapshot.session_count, 0);
        CHECK(!gb_server_ota_report_progress(hd.server, 70));
        CHECK(!gb_server_ota_report_result(hd.server, false, GB_OTA_ERR_DOWNLOAD_FAIL,
                                           NULL));
        /* Establishing a new read session flushes the pending final result. */
        CHECK(establish_session(&hd, drecords[1].ltk, drecords[1].ltk_id, 0x6005u,
                                TEST_UTC_SESSION));
        CHECK(client_pop_encrypted(&hd, buf, sizeof(buf), &len));
        CHECK(len >= 3);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_PROGRESS_REPORT);
        CHECK_INT_EQ(buf[1], 70);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 2, len - 2, &tlvs));
        const gb_tlv_item *st = ota_tlv(&tlvs, 0x01);
        CHECK(st != NULL && st->length == 1 && st->value[0] == GB_OTA_STATUS_FAILED);
        const gb_tlv_item *err = ota_tlv(&tlvs, 0x03);
        CHECK(err != NULL && err->length == 2 &&
              read_u16_le(err->value) == GB_OTA_ERR_DOWNLOAD_FAIL);
        gb_tlv_list_free(&tlvs);
        /* Pending flag cleared: a second session gets no stale report. */
        CHECK(establish_session(&hd, drecords[1].ltk, drecords[1].ltk_id, 0x6006u,
                                TEST_UTC_SESSION));
        CHECK(!client_pop_encrypted(&hd, buf, sizeof(buf), &len));
        harness_free(&hd);
    }

    /* gb_server_ota_set_status restores persisted state for 0x6D without sending. */
    {
        ops.query_status = NULL;
        gb_server_set_ota_callbacks(h.server, &ops, &cap);
        gb_ota_status restored;
        memset(&restored, 0, sizeof(restored));
        restored.has_task = true;
        restored.job_id = 0xCAFEBABEu;
        strcpy(restored.new_version, "4.0.0");
        restored.progress = 55;
        restored.has_upgrade_status = true;
        restored.upgrade_status = GB_OTA_STATUS_FAILED;
        restored.has_errno = true;
        restored.errno_code = GB_OTA_ERR_VERIFY_FAIL;
        gb_server_ota_set_status(h.server, &restored);
        CHECK(!client_pop_encrypted(&h, buf, sizeof(buf), &len));
        gb_ota_status got;
        memset(&got, 0, sizeof(got));
        CHECK(gb_server_ota_get_status(h.server, &got));
        CHECK(got.has_task && got.job_id == 0xCAFEBABEu);
        CHECK_STR_EQ(got.new_version, "4.0.0");
        CHECK_INT_EQ(got.progress, 55);
        CHECK(got.has_upgrade_status &&
              got.upgrade_status == GB_OTA_STATUS_FAILED);
        CHECK(got.has_errno && got.errno_code == GB_OTA_ERR_VERIFY_FAIL);
        uint8_t txid = 0x81;
        CHECK(client_session_send(&h, GB_OP_OTA_STATUS_REQ, &txid, 1));
        CHECK(client_pop_encrypted(&h, buf, sizeof(buf), &len));
        CHECK(len >= 18);
        CHECK_INT_EQ(buf[0], GB_OP_OTA_STATUS_RSP);
        CHECK_INT_EQ(buf[2], GB_OTA_SUCCESS);
        CHECK_INT_EQ(buf[14], 55);
        gb_tlv_list tlvs;
        CHECK(ota_decode_tlvs(buf + 15, len - 15, &tlvs));
        const gb_tlv_item *st = ota_tlv(&tlvs, 0x01);
        CHECK(st != NULL && st->value[0] == GB_OTA_STATUS_FAILED);
        const gb_tlv_item *err = ota_tlv(&tlvs, 0x03);
        CHECK(err != NULL && read_u16_le(err->value) == GB_OTA_ERR_VERIFY_FAIL);
        gb_tlv_list_free(&tlvs);
    }

    harness_free(&h);
    GbProduct_Delete(product);
}

int main(void)
{
    TEST_RUN(test_full_flow);
    TEST_RUN(test_association_errors);
    TEST_RUN(test_ble_netconfig);
    TEST_RUN(test_ota);
    return test_summary("stack");
}
