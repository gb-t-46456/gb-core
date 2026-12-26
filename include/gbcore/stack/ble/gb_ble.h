#ifndef GBCORE_GB_BLE_H
#define GBCORE_GB_BLE_H

#include "gbcore/stack/codec/gb_codec.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* BLE direct communication constants (GB/T 46456 Part 1 §7.1.5, table 7-1-11).
 * The 0xFFF0 service UUID is the interconnection service placeholder from the
 * standard; production devices must apply to the Bluetooth SIG for the
 * assigned UUID. */
#define GB_BLE_SERVICE_UUID 0xFFF0u
#define GB_BLE_CHARACTERISTIC_NOTIFY_UUID 0xFFF1u
#define GB_BLE_CHARACTERISTIC_WRITE_UUID 0xFFF2u

/* BLE advertising (Part 1 §8.1.2.1, table 8-1-7). */
#define GB_BLE_ADV_MAX_DATA 31u
#define GB_BLE_AD_TYPE_FLAGS 0x01u
#define GB_BLE_AD_TYPE_SERVICE_DATA_16 0x16u
#define GB_BLE_ADV_FLAGS_LE_GENERAL 0x06u
#define GB_BLE_DEVICE_ID_LENGTH 11u
#define GB_BLE_BRAND_ID_LENGTH 1u
#define GB_BLE_CATEGORY_ID_LENGTH 2u
#define GB_BLE_DESCRIPTION_CODE_LENGTH 3u
#define GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH 4u
#define GB_BLE_EXTEND_DATA_MAX 4u

/* Advertising payload inputs. Capability bits follow table 8-1-1 / §8.1.1.1.4
 * (gb_qr.h GB_CAP_* constants); bit 10 (GB_CAP_HAS_PRODUCT_INFO_QUERY_ID)
 * selects whether ProductInfoQueryID or ExtendData is carried. Strings are
 * length-exact (no NUL needed inside the struct): brand_id is 1 char,
 * category_id 2 chars, description_code 3 chars (charset 0-9 A-Z a-z),
 * product_info_query_id 4 chars, extend_data up to 4 chars. */
typedef struct gb_ble_adv_config {
    uint8_t version; /* bits0-3 adv version, bits4-7 provisioning transport version */
    uint8_t device_id[GB_BLE_DEVICE_ID_LENGTH];
    char brand_id[GB_BLE_BRAND_ID_LENGTH];
    char category_id[GB_BLE_CATEGORY_ID_LENGTH];
    char description_code[GB_BLE_DESCRIPTION_CODE_LENGTH];
    uint16_t capability;
    bool has_product_info_query_id;
    char product_info_query_id[GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH];
    bool has_extend_data;
    char extend_data[GB_BLE_EXTEND_DATA_MAX];
    size_t extend_data_len;
} gb_ble_adv_config;

/* Decoded advertising payload. Strings are NUL-terminated. */
typedef struct gb_ble_adv_info {
    uint8_t flags;
    uint8_t version;
    uint8_t device_id[GB_BLE_DEVICE_ID_LENGTH];
    char brand_id[GB_BLE_BRAND_ID_LENGTH + 1];
    char category_id[GB_BLE_CATEGORY_ID_LENGTH + 1];
    char description_code[GB_BLE_DESCRIPTION_CODE_LENGTH + 1];
    uint16_t capability;
    bool has_product_info_query_id;
    char product_info_query_id[GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH + 1];
    bool has_extend_data;
    char extend_data[GB_BLE_EXTEND_DATA_MAX + 1];
    size_t extend_data_len;
} gb_ble_adv_info;

/* Builds the legacy advertising payload (<= 31 bytes):
 *   AD[0]: 02 01 06 (Flags: LE general discoverable, no BR/EDR)
 *   AD[1]: <len> 16 <SVC_UUID u16 LE> <version> <DeviceID 11>
 *          <BrandID 1> <CategoryID 2> <DescriptionCode 3>
 *          <Capability u16 LE> [ProductInfoQueryID 4 | ExtendData n]
 * ProductInfoQueryID is emitted when capability bit 10 is set (4 chars
 * required), otherwise ExtendData (0-4 chars) is emitted. */
bool gb_ble_adv_build(const gb_ble_adv_config *config, gb_buf *out);

/* Parses a legacy advertising payload produced by gb_ble_adv_build(). Accepts
 * 27..31 bytes (no optional field, or 4-byte ProductInfoQueryID/ExtendData);
 * when capability bit 10 is set any trailing bytes after the 4-byte
 * ProductInfoQueryID are kept as ExtendData (<= 4 chars). */
bool gb_ble_adv_parse(const uint8_t *data, size_t len, gb_ble_adv_info *out);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_BLE_H */
