#include "test_util.h"

#include "gbcore/stack/codec/gb_codec.h"
#include <gbcore/model/gb_model.h>
#include "gb_runtime.h"
#include "gbcore/stack/qr/gb_qr.h"

#include <stdlib.h>

static void test_hex_base64(void)
{
    char out[64];
    uint8_t bin[16];
    size_t bin_len = 0;
    const uint8_t raw[] = { 0x00, 0xAB, 0xFF, 0x10 };

    CHECK_INT_EQ(gb_hex_encode(raw, sizeof(raw), out, false), 8);
    CHECK_STR_EQ(out, "00abff10");
    CHECK_INT_EQ(gb_hex_encode(raw, sizeof(raw), out, true), 8);
    CHECK_STR_EQ(out, "00ABFF10");
    CHECK(gb_hex_decode("00aBfF10", bin, &bin_len));
    CHECK_INT_EQ(bin_len, sizeof(raw));
    CHECK_BYTES_EQ(bin, raw, sizeof(raw));
    CHECK(!gb_hex_decode("abc", bin, &bin_len));
    CHECK(!gb_hex_decode("zz", bin, &bin_len));

    const uint8_t fbff[] = { 0xFB, 0xFF };
    CHECK_INT_EQ(gb_base64_encode(fbff, sizeof(fbff), out, false, true), 4);
    CHECK_STR_EQ(out, "+/8=");
    CHECK_INT_EQ(gb_base64_encode(fbff, sizeof(fbff), out, true, false), 3);
    CHECK_STR_EQ(out, "-_8");
    CHECK(gb_base64url_decode("-_8", 3, bin, sizeof(bin), &bin_len));
    CHECK_INT_EQ(bin_len, 2);
    CHECK_BYTES_EQ(bin, fbff, 2);
    CHECK(!gb_base64url_decode("-_8=", 4, bin, sizeof(bin), &bin_len));
    CHECK(!gb_base64url_decode("-__", 3, bin, sizeof(bin), &bin_len)); /* non-canonical */
    CHECK(!gb_base64url_decode("A", 1, bin, sizeof(bin), &bin_len));

    CHECK(gb_utf8_valid((const uint8_t *)"hello \xE4\xB8\xAD\xE6\x96\x87", 12));
    const uint8_t overlong[] = { 0xC0, 0xAF };
    const uint8_t surrogate[] = { 0xED, 0xA0, 0x80 };
    const uint8_t lone[] = { 0x80 };
    CHECK(!gb_utf8_valid(overlong, sizeof(overlong)));
    CHECK(!gb_utf8_valid(surrogate, sizeof(surrogate)));
    CHECK(!gb_utf8_valid(lone, sizeof(lone)));
}

static void test_var_length(void)
{
    static const uint16_t values[] = { 0, 1, 127, 128, 300, 2047, 2048, 4096, 65535 };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        uint8_t enc[3];
        size_t enc_len = 0;
        uint8_t padded[5] = { 0 };
        CHECK(gb_var_length_encode(values[i], enc, &enc_len));
        CHECK(enc_len >= 1 && enc_len <= 3);
        memcpy(padded, enc, enc_len);
        size_t off = 0;
        uint16_t decoded = 0;
        CHECK(gb_var_length_decode(padded, enc_len, &off, &decoded));
        CHECK_INT_EQ(decoded, values[i]);
        CHECK_INT_EQ(off, enc_len);
    }
    uint8_t bad[] = { 0x80 };
    size_t off = 0;
    uint16_t value = 0;
    CHECK(!gb_var_length_decode(bad, sizeof(bad), &off, &value));
    uint8_t bad2[] = { 0xC0, 0x00 };
    off = 0;
    CHECK(!gb_var_length_decode(bad2, sizeof(bad2), &off, &value));
}

static void test_tlv(void)
{
    gb_tlv_list list;
    gb_tlv_list_init(&list);
    const uint8_t v1[] = { 1 };
    const uint8_t v2[] = { 0xAA, 0xBB };
    CHECK(gb_tlv_list_add(&list, 0x0201, v1, 1));
    CHECK(gb_tlv_list_add(&list, 0x0302, v2, 2));
    CHECK(gb_tlv_list_add(&list, 0x0000, NULL, 0));

    gb_buf buf;
    gb_buf_init(&buf);
    CHECK(gb_tlv_encode(&list, &buf));
    CHECK_INT_EQ(buf.data[0], 0x02);
    CHECK_INT_EQ(buf.data[1], 0x01);
    CHECK_INT_EQ(buf.data[2], 1);
    CHECK_INT_EQ(buf.data[3], 1);

    gb_tlv_list decoded;
    gb_tlv_list_init(&decoded);
    CHECK(gb_tlv_decode(buf.data, buf.len, &decoded));
    CHECK_INT_EQ(decoded.count, 3);
    CHECK_INT_EQ(decoded.items[0].tag, 0x0201);
    CHECK_INT_EQ(decoded.items[1].tag, 0x0302);
    CHECK_INT_EQ(decoded.items[1].length, 2);
    CHECK_BYTES_EQ(decoded.items[1].value, v2, 2);
    CHECK(!gb_tlv_decode(buf.data, buf.len - 1, &decoded));
    gb_tlv_list_free(&decoded);
    gb_buf_clear(&buf);

    gb_tlv_list small;
    gb_tlv_list_init(&small);
    CHECK(gb_tlv_list_add(&small, 0x01, v1, 1));
    CHECK(gb_tlv_list_add(&small, 0x02, v2, 2));
    CHECK(gb_tlv_list_add(&small, 0x00, NULL, 0));

    CHECK(gb_nested_tlv_encode(&small, &buf));
    CHECK_INT_EQ(buf.len, 3 + 4 + 2);
    CHECK_INT_EQ(buf.data[0], 0x01);
    gb_tlv_list_init(&decoded);
    CHECK(gb_nested_tlv_decode(buf.data, buf.len, &decoded));
    CHECK_INT_EQ(decoded.count, 3);
    CHECK_INT_EQ(decoded.items[0].tag, 0x01);
    CHECK_INT_EQ(decoded.items[1].tag, 0x02);
    gb_tlv_list_free(&decoded);
    gb_buf_clear(&buf);

    CHECK(gb_tlv8_encode(&small, &buf));
    CHECK_INT_EQ(buf.len, 3 + 4 + 2);
    gb_tlv_list_init(&decoded);
    CHECK(gb_tlv8_decode(buf.data, buf.len, &decoded));
    CHECK_INT_EQ(decoded.count, 3);
    CHECK_INT_EQ(decoded.items[1].tag, 0x02);
    gb_tlv_list_free(&decoded);
    gb_buf_free(&buf);
    gb_tlv_list_free(&small);
    gb_tlv_list_free(&list);

    gb_tlv_list oversized;
    gb_tlv_list_init(&oversized);
    uint8_t big[300];
    memset(big, 0x11, sizeof(big));
    CHECK(gb_tlv_list_add(&oversized, 1, big, sizeof(big)));
    gb_buf_init(&buf);
    CHECK(gb_tlv_encode(&oversized, &buf)); /* 2-byte var length */
    CHECK_INT_EQ(buf.len, 2 + 2 + 300);
    gb_tlv_list_free(&oversized);
    gb_buf_free(&buf);
}

static void test_wire_values(void)
{
    gb_buf buf;
    gb_value *decoded = NULL;

    gb_buf_init(&buf);
    gb_value *v = gb_value_new_bool(true);
    CHECK(gb_value_encode_wire(v, GB_FORMAT_BOOL, 0, &buf));
    CHECK_INT_EQ(buf.len, 1);
    CHECK_INT_EQ(buf.data[0], 1);
    CHECK(gb_value_decode_wire(buf.data, buf.len, GB_FORMAT_BOOL, &decoded));
    CHECK(decoded && decoded->type == GB_VALUE_BOOL && decoded->as.b);
    gb_value_free(decoded);
    gb_value_free(v);
    gb_buf_clear(&buf);

    v = gb_value_new_unsigned(0x1234);
    CHECK(gb_value_encode_wire(v, GB_FORMAT_UINT16, 0, &buf));
    CHECK_INT_EQ(buf.len, 2);
    CHECK_INT_EQ(buf.data[0], 0x34);
    CHECK_INT_EQ(buf.data[1], 0x12);
    CHECK(gb_value_decode_wire(buf.data, buf.len, GB_FORMAT_UINT16, &decoded));
    uint64_t u = 0;
    CHECK(gb_value_as_u64(decoded, &u));
    CHECK_INT_EQ(u, 0x1234);
    gb_value_free(decoded);
    gb_value_free(v);
    gb_buf_clear(&buf);

    v = gb_value_new_signed(-5);
    CHECK(gb_value_encode_wire(v, GB_FORMAT_INT32, 0, &buf));
    CHECK_INT_EQ(buf.len, 4);
    CHECK(gb_value_decode_wire(buf.data, buf.len, GB_FORMAT_INT32, &decoded));
    int64_t i = 0;
    CHECK(gb_value_as_i64(decoded, &i));
    CHECK_INT_EQ(i, -5);
    gb_value_free(decoded);
    gb_value_free(v);
    gb_buf_clear(&buf);

    v = gb_value_new_signed(-300);
    CHECK(gb_value_encode_wire(v, GB_FORMAT_SCALED16, -2, &buf));
    CHECK_INT_EQ(buf.len, 3);
    CHECK_INT_EQ((int8_t)buf.data[0], -2);
    CHECK(gb_value_decode_wire(buf.data, buf.len, GB_FORMAT_SCALED16, &decoded));
    CHECK(gb_value_as_i64(decoded, &i));
    CHECK_INT_EQ(i, -300);
    gb_value_free(decoded);
    gb_value_free(v);
    gb_buf_clear(&buf);

    v = gb_value_new_string("lamp");
    CHECK(gb_value_encode_wire(v, GB_FORMAT_STRING, 0, &buf));
    CHECK_INT_EQ(buf.len, 4);
    char utf8[32];
    size_t utf8_len = 0;
    CHECK(gb_value_decode_wire_strict(buf.data, buf.len, GB_FORMAT_STRING,
                                      utf8, sizeof(utf8), &utf8_len));
    CHECK_INT_EQ(utf8_len, 4);
    CHECK_BYTES_EQ(utf8, "lamp", 4);
    CHECK(gb_value_decode_wire(buf.data, buf.len, GB_FORMAT_STRING, &decoded));
    CHECK_STR_EQ(gb_value_string(decoded, NULL), "lamp");
    gb_value_free(decoded);
    gb_value_free(v);
    gb_buf_clear(&buf);

    const uint8_t bad_utf8[] = { 0xC0, 0xAF };
    CHECK(!gb_value_decode_wire_strict(bad_utf8, sizeof(bad_utf8), GB_FORMAT_STRING,
                                       utf8, sizeof(utf8), &utf8_len));
    const uint8_t wrong_len[] = { 1, 2 };
    CHECK(!gb_value_decode_wire_strict(wrong_len, sizeof(wrong_len), GB_FORMAT_UINT32,
                                       utf8, sizeof(utf8), &utf8_len));

    const uint8_t bytes[] = { 0x01, 0x02, 0x03 };
    v = gb_value_new_bytes(bytes, sizeof(bytes));
    CHECK(gb_value_encode_wire(v, GB_FORMAT_UINT8_ARRAY, 0, &buf));
    CHECK_INT_EQ(buf.len, 3);
    CHECK(gb_value_decode_wire(buf.data, buf.len, GB_FORMAT_UINT8_ARRAY, &decoded));
    CHECK(decoded && decoded->type == GB_VALUE_BYTES && decoded->as.bytes.len == 3);
    gb_value_free(decoded);
    gb_value_free(v);
    gb_buf_free(&buf);
}

static void test_cbor(void)
{
    gb_value *obj = gb_value_new_object();
    CHECK(obj != NULL);
    CHECK(gb_value_object_put(obj, "a", gb_value_new_unsigned(1)));
    CHECK(gb_value_object_put(obj, "12", gb_value_new_string("x")));
    CHECK(gb_value_object_put(obj, "2", gb_value_new_bool(true)));
    gb_value *arr = gb_value_new_array();
    CHECK(gb_value_array_push(arr, gb_value_new_signed(-10)));
    CHECK(gb_value_object_put(obj, "arr", arr));

    gb_buf buf;
    gb_buf_init(&buf);
    CHECK(gb_cbor_encode(obj, &buf));
    /* Map(4): numeric keys sort first as CBOR ints ("2", "12"), then text keys. */
    CHECK_INT_EQ(buf.data[0], 0xA4);
    CHECK_INT_EQ(buf.data[1], 0x02);
    CHECK_INT_EQ(buf.data[2], 0xF5);
    CHECK_INT_EQ(buf.data[3], 0x0C);
    CHECK_INT_EQ(buf.data[4], 0x61);
    CHECK_INT_EQ(buf.data[5], 'x');

    gb_value *decoded = NULL;
    CHECK(gb_cbor_decode(buf.data, buf.len, &decoded));
    CHECK(decoded && decoded->type == GB_VALUE_OBJECT);
    gb_value *v2 = gb_value_object_get(decoded, "2");
    CHECK(v2 && v2->type == GB_VALUE_BOOL && v2->as.b);
    gb_value *v12 = gb_value_object_get(decoded, "12");
    CHECK(v12 && v12->type == GB_VALUE_STRING);
    CHECK_STR_EQ(gb_value_string(v12, NULL), "x");
    gb_value *varr = gb_value_object_get(decoded, "arr");
    CHECK(varr && varr->type == GB_VALUE_ARRAY && varr->as.array.count == 1);
    CHECK_INT_EQ(varr->as.array.items[0]->as.i, -10);
    gb_value_free(decoded);
    CHECK(!gb_cbor_decode(buf.data, buf.len - 1, &decoded));
    gb_value_free(obj);
    gb_buf_free(&buf);

    /* Deterministic encoding is independent of insertion order. */
    gb_value *a = gb_value_new_object();
    gb_value *b = gb_value_new_object();
    CHECK(gb_value_object_put(a, "b", gb_value_new_unsigned(2)));
    CHECK(gb_value_object_put(a, "a", gb_value_new_unsigned(1)));
    CHECK(gb_value_object_put(b, "a", gb_value_new_unsigned(1)));
    CHECK(gb_value_object_put(b, "b", gb_value_new_unsigned(2)));
    gb_buf ba, bb;
    gb_buf_init(&ba);
    gb_buf_init(&bb);
    CHECK(gb_cbor_encode(a, &ba));
    CHECK(gb_cbor_encode(b, &bb));
    CHECK_INT_EQ(ba.len, bb.len);
    CHECK_BYTES_EQ(ba.data, bb.data, ba.len);
    gb_buf_free(&ba);
    gb_buf_free(&bb);
    gb_value_free(a);
    gb_value_free(b);
}

static void test_passcode(void)
{
    const char *first10 = "1357924680";
    CHECK(gb_passcode_is_allowed_first10(first10));
    CHECK(!gb_passcode_is_allowed_first10("0000000000"));
    CHECK(!gb_passcode_is_allowed_first10("0123456789"));
    CHECK(!gb_passcode_is_allowed_first10("9876543210"));
    CHECK(!gb_passcode_is_allowed_first10("123456789"));
    int check = gb_passcode_check_digit(first10);
    CHECK(check >= 0 && check <= 9);
    char full[12];
    snprintf(full, sizeof(full), "%s%d", first10, check);
    CHECK(gb_passcode_is_valid(full));
    CHECK(!gb_passcode_is_valid("13579246800"));
    full[10] = (char)('0' + ((check + 1) % 10));
    CHECK(!gb_passcode_is_valid(full));

    char formatted[14];
    snprintf(full, sizeof(full), "%s%d", first10, check);
    CHECK(gb_passcode_format(full, formatted));
    /* Format is XXXX-XXX-XXXX over all 11 digits: 1357-924-680<check>. */
    char expected[14];
    snprintf(expected, sizeof(expected), "1357-924-680%c", full[10]);
    CHECK_STR_EQ(formatted, expected);
    CHECK(!gb_passcode_format("123", formatted));
}

static void test_qr(void)
{
    const uint8_t did[11] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
                              0x07, 0x08, 0x09, 0x0A, 0x0B };
    char qr_text[256];
    char pc[12];
    snprintf(pc, sizeof(pc), "1357924680%d", gb_passcode_check_digit("1357924680"));
    CHECK(gb_qr_encode_device(did, "192.168.1.10", 46456, pc,
                              GB_CAP_SIMULATOR_DEFAULT, "G", "000", "query1",
                              qr_text, sizeof(qr_text)));
    CHECK(strncmp(qr_text, "gb=", 3) == 0);
    CHECK(strstr(qr_text, "&m=v1.") != NULL);
    CHECK(strlen(qr_text) <= GB_QR_MAX_LENGTH);

    gb_qr parsed;
    memset(&parsed, 0, sizeof(parsed));
    CHECK(gb_qr_parse(qr_text, &parsed));
    CHECK_BYTES_EQ(parsed.did, did, 11);
    CHECK_STR_EQ(parsed.host, "192.168.1.10");
    CHECK_INT_EQ(parsed.port, 46456);
    CHECK_STR_EQ(parsed.passcode, pc);
    CHECK_INT_EQ(parsed.passcode_source, GB_PASSCODE_SCAN_PRODUCT_QR);
    CHECK(parsed.has_capability);
    CHECK_INT_EQ(parsed.capability, GB_CAP_SIMULATOR_DEFAULT);
    CHECK(parsed.has_query_id);
    CHECK_STR_EQ(parsed.query_id, "query1");
    CHECK(parsed.has_brand_id);
    CHECK_STR_EQ(parsed.brand_id, "G");
    CHECK(parsed.has_description_code);
    CHECK_BYTES_EQ(parsed.description_code, "000", 3);

    char https[320];
    snprintf(https, sizeof(https), "https://example.com/add#%s", qr_text);
    CHECK(gb_qr_parse(https, &parsed));
    CHECK_BYTES_EQ(parsed.did, did, 11);

    /* Flip a character inside the payload to trigger CRC failure. */
    char tampered[256];
    strcpy(tampered, qr_text);
    char *eq = strchr(tampered, '=');
    CHECK(eq != NULL && eq[1] != '\0');
    eq[1] = (eq[1] == 'A') ? 'B' : 'A';
    CHECK(!gb_qr_parse(tampered, &parsed));

    /* Legacy `gb-t-46456://` scheme compatibility has been removed. */
    CHECK(!gb_qr_parse("gb-t-46456://add?v=1&did=0102030405060708090a0b&host=192.168.1.10&port=46456&psrc=00&ps=13579246800", &parsed));
    CHECK(!gb_qr_parse("gb-t-46456://add?v=2&did=0102030405060708090a0b&host=192.168.1.10&port=46456&psrc=00&ps=13579246800", &parsed));

    const uint8_t vendor[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    char hint[128];
    CHECK(gb_qr_connection_hint_encode(vendor, "192.168.1.10", 46456,
                                       hint, sizeof(hint)));
    CHECK(strncmp(hint, "v1.", 3) == 0);
    uint8_t out_vendor[8];
    char out_host[64];
    uint16_t out_port = 0;
    CHECK(gb_qr_connection_hint_decode(hint, out_vendor, out_host,
                                       sizeof(out_host), &out_port));
    CHECK_BYTES_EQ(out_vendor, vendor, 8);
    CHECK_STR_EQ(out_host, "192.168.1.10");
    CHECK_INT_EQ(out_port, 46456);

    CHECK(gb_qr_validate_host("example.com"));
    CHECK(gb_qr_validate_host("192.168.1.1"));
    CHECK(!gb_qr_validate_host("bad host"));
    CHECK(!gb_qr_validate_host(""));
    CHECK(!gb_qr_validate_host("http://x"));
    CHECK(!gb_qr_validate_host("a?b"));
}

#define CODEC_DEVICE_URN \
    "urn:gb-iish:device:dimming-lighting:00000000:gb:dimming-lighting:1"
#define CODEC_POWER_URN "urn:gb-iish:property:power:0001:gb:power:1"
#define CODEC_BRIGHTNESS_URN "urn:gb-iish:property:brightness:0002:gb:brightness:1"
#define CODEC_NAME_URN "urn:gb-iish:property:name:0003:gb:name:1"

static GbProperty *make_codec_property(uint16_t iid, const char *slug,
                                       uint32_t uuid, GbFormat format,
                                       GbAccess access, const char *description,
                                       const char *type_urn, int max_length)
{
    GbProperty *property = GbProperty_NewInstance(
        iid, "gb-iish", slug, uuid, "gb", format, access, NULL);
    if (!property) return NULL;
    GbProperty_SetTypeUrn(property, type_urn);
    GbProperty_SetDescription(property, description);
    if (max_length > 0) property->maxLength = (uint16_t)max_length;
    return property;
}

static bool add_codec_property(GbService *service, GbProperty *property)
{
    if (!property) return false;
    if (GbList_AddTail(&service->properties, property) == NULL) {
        GbProperty_Delete(property);
        return false;
    }
    return true;
}

static GbProduct *make_codec_product(void)
{
    GbProduct *product = GbProduct_New();
    if (!product) return NULL;
    GbProduct_SetTypeUrn(product, CODEC_DEVICE_URN);
    GbProduct_SetDescription(product, "调光灯");

    GbService *service = GbService_NewInstance(1, "gb-iish", "light",
                                               0x0001, "gb");
    if (!service) goto fail;
    GbService_SetTypeUrn(service, "urn:gb-iish:service:light:0001:gb:light:1");
    GbService_SetDescription(service, "灯");
    if (GbList_AddTail(&product->device.services, service) == NULL) {
        GbService_Delete(service);
        goto fail;
    }

    GbProperty *power = make_codec_property(
        1, "power", 0x0001, GB_MODEL_FORMAT_BOOL,
        GB_ACCESS_READ | GB_ACCESS_WRITE, "开关", CODEC_POWER_URN, -1);
    if (!add_codec_property(service, power)) goto fail;

    GbProperty *brightness = make_codec_property(
        2, "brightness", 0x0002, GB_MODEL_FORMAT_UINT8,
        GB_ACCESS_READ | GB_ACCESS_WRITE, "亮度", CODEC_BRIGHTNESS_URN, -1);
    if (!add_codec_property(service, brightness)) goto fail;
    {
        GbJsonValue *min = GbJsonValue_NewInteger(0);
        GbJsonValue *max = GbJsonValue_NewInteger(100);
        GbJsonValue *step = GbJsonValue_NewInteger(2);
        if (!min || !max || !step) {
            if (min) GbJsonValue_Delete(min);
            if (max) GbJsonValue_Delete(max);
            if (step) GbJsonValue_Delete(step);
            goto fail;
        }
        brightness->valueRange = GbValueRange_New(min, max, step);
        GbJsonValue_Delete(min);
        GbJsonValue_Delete(max);
        GbJsonValue_Delete(step);
        if (!brightness->valueRange) goto fail;
    }

    GbProperty *name = make_codec_property(
        3, "name", 0x0003, GB_MODEL_FORMAT_STRING, GB_ACCESS_READ,
        "名称", CODEC_NAME_URN, 4);
    if (!add_codec_property(service, name)) goto fail;

    return product;

fail:
    GbProduct_Delete(product);
    return NULL;
}

static void test_model_helpers(void)
{
    GbProduct *product = make_codec_product();
    CHECK(product != NULL);
    if (!product) return;

    gb_device_type_info info;
    memset(&info, 0, sizeof(info));
    CHECK(gb_device_type_parse(product->type_urn, &info));
    CHECK_STR_EQ(info.slug, "dimming-lighting");
    CHECK_STR_EQ(info.category_id, "00");
    uint8_t model_id[11];
    gb_device_type_model_id(&info, model_id);
    uint8_t category_code[3];
    gb_device_type_category_code(&info, category_code);
    CHECK_INT_EQ(category_code[0], 0x00);
    CHECK_INT_EQ(category_code[1], '0');
    CHECK_INT_EQ(category_code[2], '0');
    CHECK(model_id[0] == 0x00 && model_id[1] == 'G' && model_id[2] == 'B');
    CHECK(!gb_device_type_parse("urn:gb-iish:property:x:0001", &info));
    CHECK(!gb_device_type_parse("not-a-urn", &info));

    char name[64];
    gb_naming_name(CODEC_POWER_URN, name, sizeof(name));
    CHECK_STR_EQ(name, "power");
    uint16_t code = 0;
    CHECK(gb_naming_type_code(CODEC_BRIGHTNESS_URN, &code));
    CHECK_INT_EQ(code, 0x0002);
    gb_naming_camel_case("set-brightness level", name, sizeof(name));
    CHECK_STR_EQ(name, "setBrightnessLevel");
    gb_naming_upper_camel_case("dimming-lighting", name, sizeof(name));
    CHECK_STR_EQ(name, "DimmingLighting");
    gb_naming_safe_name("hello-world 1", name, sizeof(name));
    CHECK_STR_EQ(name, "hello-world-1");
    CHECK(gb_urn_suffix_equal("urn:gb-iish:property:power:0001:gb:power:1",
                              "urn:gb-iish:property:power:0001"));
    CHECK(!gb_urn_suffix_equal("urn:gb-iish:property:power:0001",
                               "urn:gb-iish:property:switch:0001"));

    gb_runtime_model model;
    bool model_ok = gb_runtime_model_build(product, &model);
    CHECK(model_ok);
    if (!model_ok) {
        GbProduct_Delete(product);
        return;
    }
    gb_runtime_store instance;
    memset(&instance, 0, sizeof(instance));
    CHECK(gb_runtime_store_init(&model, &instance));
    CHECK_INT_EQ(gb_runtime_property_count(&model), 3);
    const gb_runtime_property *p = gb_runtime_find_property(&model, 1, 2);
    CHECK(p != NULL && p->iid == 2);
    CHECK(gb_runtime_find_property(&model, 1, 9) == NULL);
    CHECK_INT_EQ(gb_runtime_find_property_index(&model, 1, 3), 2);

    const gb_value *dv = gb_runtime_property_value_const(&instance, 1, 1);
    uint64_t u = 99;
    CHECK(dv && gb_value_as_u64(dv, &u));
    CHECK_INT_EQ(u, 0);
    const gb_value *s = gb_runtime_property_value_const(&instance, 1, 3);
    CHECK(s && s->type == GB_VALUE_STRING && s->as.bytes.len == 0);

    gb_value *v50 = gb_value_new_unsigned(50);
    gb_value *v51 = gb_value_new_unsigned(51);
    gb_value *v101 = gb_value_new_unsigned(101);
    CHECK(gb_runtime_validate_property_value(p, v50));
    CHECK(!gb_runtime_validate_property_value(p, v51));
    CHECK(!gb_runtime_validate_property_value(p, v101));
    CHECK(gb_runtime_set_property_value(&instance, 1, 2, v50, true));
    CHECK(!gb_runtime_set_property_value(&instance, 1, 3, v50, true)); /* read-only */
    CHECK(!gb_runtime_set_property_value(&instance, 1, 2, v51, true));
    CHECK_INT_EQ(gb_runtime_property_value_const(&instance, 1, 2)->as.u, 50);
    gb_value_free(v50);
    gb_value_free(v51);
    gb_value_free(v101);

    /* Strict wire decode: wrong length / invalid UTF-8 => format error 2,
     * out-of-range => 10. */
    gb_value *out = NULL;
    const uint8_t five[] = { 50 };
    const uint8_t bad_step[] = { 51 };
    const uint8_t too_long[] = "hello";
    const uint8_t ok_name[] = "lamp";
    CHECK_INT_EQ(gb_runtime_decode_wire_strict(p, five, 1, &out), 0);
    CHECK(out && out->type == GB_VALUE_UNSIGNED && out->as.u == 50);
    gb_value_free(out);
    out = NULL;
    CHECK_INT_EQ(gb_runtime_decode_wire_strict(p, bad_step, 1, &out), 10);
    CHECK(out == NULL);
    CHECK_INT_EQ(gb_runtime_decode_wire_strict(p, five, 2, &out), 2);
    const gb_runtime_property *sp = gb_runtime_find_property(&model, 1, 3);
    CHECK_INT_EQ(gb_runtime_decode_wire_strict(sp, too_long, 5, &out), 2);
    CHECK_INT_EQ(gb_runtime_decode_wire_strict(sp, ok_name, 4, &out), 0);
    gb_value_free(out);

    gb_value *v42 = gb_value_new_unsigned(42);
    gb_runtime_override ov = {
        .service_iid = 1, .property_iid = 2, .value = v42
    };
    gb_runtime_store custom;
    memset(&custom, 0, sizeof(custom));
    CHECK(gb_runtime_store_init_with_overrides(&model, &ov, 1, &custom));
    CHECK_INT_EQ(gb_runtime_property_value_const(&custom, 1, 2)->as.u, 42);
    gb_runtime_store_reset_defaults(&custom);
    CHECK_INT_EQ(gb_runtime_property_value_const(&custom, 1, 2)->as.u, 0);
    gb_runtime_store_free(&custom);
    gb_value_free(v42);

    gb_buf cbor;
    gb_buf_init(&cbor);
    CHECK(gb_runtime_encode_cbor(&model, model_id, sizeof(model_id), &cbor));
    CHECK(cbor.len > 16);
    CHECK_INT_EQ(cbor.data[0] >> 5, 5); /* top-level CBOR map */
    gb_value *model_value = NULL;
    CHECK(gb_cbor_decode(cbor.data, cbor.len, &model_value));
    CHECK(model_value && model_value->type == GB_VALUE_OBJECT);
    CHECK(gb_value_object_get(model_value, "1") != NULL);
    CHECK(gb_value_object_get(model_value, "4") != NULL);
    gb_value_free(model_value);
    gb_buf_free(&cbor);

    gb_runtime_store_free(&instance);
    gb_runtime_model_free(&model);
    GbProduct_Delete(product);
}

int main(void)
{
    TEST_RUN(test_hex_base64);
    TEST_RUN(test_var_length);
    TEST_RUN(test_tlv);
    TEST_RUN(test_wire_values);
    TEST_RUN(test_cbor);
    TEST_RUN(test_passcode);
    TEST_RUN(test_qr);
    TEST_RUN(test_model_helpers);
    return test_summary("test_codec");
}
