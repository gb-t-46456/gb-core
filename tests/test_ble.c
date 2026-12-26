#include "test_util.h"

#include "gbcore/stack/ble/gb_ble.h"
#include "gbcore/stack/crypto/gb_crypto.h"
#include "gbcore/stack/qr/gb_qr.h"
#include "gbcore/stack/server/gb_server.h"
#include "gbcore/stack/transport/gb_session.h"

#include <stdlib.h>

static void make_adv_config(gb_ble_adv_config *config, uint16_t capability)
{
    memset(config, 0, sizeof(*config));
    config->version = 0x00;
    for (size_t i = 0; i < sizeof(config->device_id); i++)
        config->device_id[i] = (uint8_t)(0x10 + i);
    memcpy(config->brand_id, "0", 1);
    memcpy(config->category_id, "I8", 2);
    memcpy(config->description_code, "000", 3);
    config->capability = capability;
}

static void test_adv_build_minimal(void)
{
    gb_ble_adv_config config;
    make_adv_config(&config, GB_CAP_SIMULATOR_DEFAULT & ~GB_CAP_HAS_PRODUCT_INFO_QUERY_ID);
    gb_buf out;
    gb_buf_init(&out);
    CHECK(gb_ble_adv_build(&config, &out));
    CHECK_INT_EQ(out.len, 27);

    static const uint8_t expected_prefix[] = {
        0x02, 0x01, 0x06,
        23, 0x16, 0xF0, 0xFF, 0x00
    };
    CHECK_BYTES_EQ(out.data, expected_prefix, sizeof(expected_prefix));
    CHECK_BYTES_EQ(out.data + 8, config.device_id, 11);
    CHECK(out.data[19] == '0' && out.data[20] == 'I' && out.data[21] == '8');
    CHECK_BYTES_EQ(out.data + 22, "000", 3);
    uint16_t capability = (uint16_t)(out.data[25] | ((uint16_t)out.data[26] << 8));
    CHECK_INT_EQ(capability, config.capability);

    gb_ble_adv_info info;
    CHECK(gb_ble_adv_parse(out.data, out.len, &info));
    CHECK_INT_EQ(info.flags, 0x06);
    CHECK_INT_EQ(info.version, 0x00);
    CHECK_BYTES_EQ(info.device_id, config.device_id, 11);
    CHECK_STR_EQ(info.brand_id, "0");
    CHECK_STR_EQ(info.category_id, "I8");
    CHECK_STR_EQ(info.description_code, "000");
    CHECK_INT_EQ(info.capability, config.capability);
    CHECK(!info.has_product_info_query_id);
    CHECK(!info.has_extend_data);
    gb_buf_free(&out);
}

static void test_adv_build_with_pid(void)
{
    gb_ble_adv_config config;
    make_adv_config(&config, GB_CAP_SIMULATOR_DEFAULT);
    config.has_product_info_query_id = true;
    memcpy(config.product_info_query_id, "1000", 4);
    config.version = 0x00;
    gb_buf out;
    gb_buf_init(&out);
    CHECK(gb_ble_adv_build(&config, &out));
    CHECK_INT_EQ(out.len, 31);
    CHECK_INT_EQ(out.data[3], 27);
    CHECK_BYTES_EQ(out.data + 27, "1000", 4);

    gb_ble_adv_info info;
    CHECK(gb_ble_adv_parse(out.data, out.len, &info));
    CHECK(info.has_product_info_query_id);
    CHECK_STR_EQ(info.product_info_query_id, "1000");
    CHECK(!info.has_extend_data);
    gb_buf_free(&out);

    /* Capability bit10 set requires the 4-char PID. */
    config.has_product_info_query_id = false;
    gb_buf_init(&out);
    CHECK(!gb_ble_adv_build(&config, &out));
    gb_buf_free(&out);
    config.has_product_info_query_id = true;
    memcpy(config.product_info_query_id, "10a", 4); /* missing 4th char -> NUL */
    config.product_info_query_id[3] = '\0';
    gb_buf_init(&out);
    CHECK(!gb_ble_adv_build(&config, &out));
    gb_buf_free(&out);
}

static void test_adv_build_with_extend(void)
{
    gb_ble_adv_config config;
    make_adv_config(&config, GB_CAP_SIMULATOR_DEFAULT & ~GB_CAP_HAS_PRODUCT_INFO_QUERY_ID);
    config.has_extend_data = true;
    memcpy(config.extend_data, "A1b2", 4);
    config.extend_data_len = 4;
    gb_buf out;
    gb_buf_init(&out);
    CHECK(gb_ble_adv_build(&config, &out));
    CHECK_INT_EQ(out.len, 31);
    CHECK_BYTES_EQ(out.data + 27, "A1b2", 4);
    gb_ble_adv_info info;
    CHECK(gb_ble_adv_parse(out.data, out.len, &info));
    CHECK(!info.has_product_info_query_id);
    CHECK(info.has_extend_data);
    CHECK_STR_EQ(info.extend_data, "A1b2");
    CHECK_INT_EQ(info.extend_data_len, 4);
    gb_buf_free(&out);

    /* 2-byte extend data -> 29 bytes. */
    config.extend_data_len = 2;
    gb_buf_init(&out);
    CHECK(gb_ble_adv_build(&config, &out));
    CHECK_INT_EQ(out.len, 29);
    CHECK(gb_ble_adv_parse(out.data, out.len, &info));
    CHECK_STR_EQ(info.extend_data, "A1");
    gb_buf_free(&out);

    /* Bigger than 31-byte budget or invalid charset rejected. */
    config.extend_data_len = GB_BLE_EXTEND_DATA_MAX + 1;
    gb_buf_init(&out);
    CHECK(!gb_ble_adv_build(&config, &out));
    gb_buf_free(&out);
    config.extend_data_len = 2;
    config.category_id[0] = '-';
    gb_buf_init(&out);
    CHECK(!gb_ble_adv_build(&config, &out));
    gb_buf_free(&out);
}

static void test_adv_parse_errors(void)
{
    gb_ble_adv_config config;
    make_adv_config(&config, GB_CAP_SIMULATOR_DEFAULT);
    config.has_product_info_query_id = true;
    memcpy(config.product_info_query_id, "1000", 4);
    gb_buf out;
    gb_buf_init(&out);
    CHECK(gb_ble_adv_build(&config, &out));
    gb_ble_adv_info info;

    /* Too short / too long. */
    CHECK(!gb_ble_adv_parse(out.data, out.len - 1, &info));
    uint8_t extra[32];
    memcpy(extra, out.data, out.len);
    extra[out.len] = 0;
    CHECK(!gb_ble_adv_parse(extra, 32, &info));

    /* Wrong UUID. */
    uint8_t mutated[31];
    memcpy(mutated, out.data, out.len);
    mutated[5] = 0xEF;
    CHECK(!gb_ble_adv_parse(mutated, out.len, &info));

    /* Wrong flags. */
    memcpy(mutated, out.data, out.len);
    mutated[2] = 0x04;
    CHECK(!gb_ble_adv_parse(mutated, out.len, &info));

    /* Truncated AD length inside a valid-size buffer. */
    memcpy(mutated, out.data, out.len);
    mutated[3] = 28;
    mutated[4] = 0x16;
    CHECK(!gb_ble_adv_parse(mutated, 31, &info));

    /* Invalid category charset. */
    memcpy(mutated, out.data, out.len);
    mutated[20] = '-';
    CHECK(!gb_ble_adv_parse(mutated, out.len, &info));

    /* Invalid PID charset when bit10 is set. */
    memcpy(mutated, out.data, out.len);
    mutated[27] = ' ';
    CHECK(!gb_ble_adv_parse(mutated, out.len, &info));

    gb_buf_free(&out);
}

static void test_session_mic_lengths(void)
{
    uint8_t key[16];
    for (size_t i = 0; i < sizeof(key); i++) key[i] = (uint8_t)(0x30 + i);
    static const uint8_t plaintext[] = { 0x58, 0x00, 0x12, 0x34 };

    /* IP default: 8-byte MIC. */
    gb_session_cipher ip;
    memset(&ip, 0, sizeof(ip));
    gb_session_cipher_init(&ip, key, 0x1111u, 0x2222u, 1);
    gb_buf wire;
    gb_buf_init(&wire);
    CHECK(gb_session_seal(&ip, plaintext, sizeof(plaintext), 1, 0, NULL, NULL, &wire));
    CHECK_INT_EQ(wire.len, 1 + 2 + 4 + sizeof(plaintext) + GB_SESSION_MIC_LENGTH);

    /* Decrypting with a 4-byte-MIC cipher fails (same wire). */
    gb_session_cipher non_ip;
    memset(&non_ip, 0, sizeof(non_ip));
    gb_session_cipher_init(&non_ip, key, 0x2222u, 0x1111u, 0);
    gb_session_cipher_set_mic_length(&non_ip, GB_SESSION_MIC_LENGTH_NON_IP);
    gb_session_frame frame;
    gb_session_frame_init(&frame);
    CHECK_INT_EQ(gb_session_open(&non_ip, wire.data, wire.len, &frame),
                 GB_SESSION_OPEN_AUTH_FAILED);
    gb_session_frame_free(&frame);
    gb_buf_free(&wire);

    /* Non-IP: 4-byte MIC, wire is 4 bytes shorter. */
    gb_buf_init(&wire);
    CHECK(gb_session_seal(&non_ip, plaintext, sizeof(plaintext), 1, 0, NULL, NULL, &wire));
    CHECK_INT_EQ(wire.len, 1 + 2 + 4 + sizeof(plaintext) + GB_SESSION_MIC_LENGTH_NON_IP);
    gb_session_cipher responder;
    memset(&responder, 0, sizeof(responder));
    gb_session_cipher_init(&responder, key, 0x1111u, 0x2222u, 1);
    gb_session_cipher_set_mic_length(&responder, GB_SESSION_MIC_LENGTH_NON_IP);
    gb_session_frame_init(&frame);
    CHECK_INT_EQ(gb_session_open(&responder, wire.data, wire.len, &frame), GB_SESSION_OPEN_OK);
    if (frame.payload.len == sizeof(plaintext))
        CHECK_BYTES_EQ(frame.payload.data, plaintext, sizeof(plaintext));
    gb_session_frame_free(&frame);

    /* Tampered MIC/ciphertext rejected. */
    wire.data[wire.len - 1] ^= 0x01;
    gb_session_frame_init(&frame);
    CHECK_INT_EQ(gb_session_open(&responder, wire.data, wire.len, &frame),
                 GB_SESSION_OPEN_AUTH_FAILED);
    gb_session_frame_free(&frame);
    gb_buf_free(&wire);

    /* Invalid MIC length is ignored (stays on previous value). */
    gb_session_cipher_set_mic_length(&non_ip, 6);
    gb_buf_init(&wire);
    CHECK(gb_session_seal(&non_ip, plaintext, sizeof(plaintext), 2, 0, NULL, NULL, &wire));
    CHECK_INT_EQ(wire.len, 1 + 2 + 4 + sizeof(plaintext) + GB_SESSION_MIC_LENGTH_NON_IP);
    gb_buf_free(&wire);
}

static void test_peer_bearers(void)
{
    gb_peer ip;
    memset(&ip, 0, sizeof(ip));
    ip.address[0] = 192; ip.address[1] = 168; ip.address[2] = 1; ip.address[3] = 2;
    ip.port = 46456;
    gb_peer ble;
    gb_peer_set_ble(&ble, 3);
    gb_peer other_ble;
    gb_peer_set_ble(&other_ble, 4);
    CHECK_INT_EQ(ip.bearer, GB_PEER_BEARER_IP);
    CHECK_INT_EQ(ble.bearer, GB_PEER_BEARER_BLE);
    CHECK_INT_EQ(ble.handle, 3);
    CHECK(!gb_peer_equal(&ip, &ble));
    CHECK(!gb_peer_equal(&ble, &other_ble));
    CHECK(gb_peer_equal(&ble, &other_ble) == false);
    gb_peer ble3_again;
    gb_peer_set_ble(&ble3_again, 3);
    CHECK(gb_peer_equal(&ble, &ble3_again));
    char text[32];
    gb_peer_format(&ble, text, sizeof(text));
    CHECK_STR_EQ(text, "BLE#3");
    gb_peer_format(&ip, text, sizeof(text));
    CHECK_STR_EQ(text, "192.168.1.2:46456");
}

int main(void)
{
    TEST_RUN(test_adv_build_minimal);
    TEST_RUN(test_adv_build_with_pid);
    TEST_RUN(test_adv_build_with_extend);
    TEST_RUN(test_adv_parse_errors);
    TEST_RUN(test_session_mic_lengths);
    TEST_RUN(test_peer_bearers);
    return test_summary("ble");
}
