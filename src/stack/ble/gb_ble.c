#include "gbcore/stack/ble/gb_ble.h"

#include "gbcore/stack/qr/gb_qr.h"

#include <string.h>

#define GB_BLE_ADV_FIXED_LEN 22u /* UUID2 + version1 + DID11 + brand1 + cat2 + desc3 + cap2 */
#define GB_BLE_ADV_MIN_LEN (3u + 2u + GB_BLE_ADV_FIXED_LEN)
#define GB_BLE_ADV_MAX_LEN (GB_BLE_ADV_MIN_LEN + 4u)

static bool is_id_char(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z');
}

static bool is_id_string(const char *s, size_t len)
{
    for (size_t i = 0; i < len; i++)
        if (!is_id_char(s[i])) return false;
    return true;
}

bool gb_ble_adv_build(const gb_ble_adv_config *config, gb_buf *out)
{
    if (!config || !out) return false;
    bool has_pid = (config->capability & GB_CAP_HAS_PRODUCT_INFO_QUERY_ID) != 0;
    if (!is_id_string(config->brand_id, GB_BLE_BRAND_ID_LENGTH)) return false;
    if (!is_id_string(config->category_id, GB_BLE_CATEGORY_ID_LENGTH)) return false;
    if (!is_id_string(config->description_code, GB_BLE_DESCRIPTION_CODE_LENGTH))
        return false;
    size_t extra_len = 0;
    if (has_pid) {
        if (!config->has_product_info_query_id ||
            !is_id_string(config->product_info_query_id,
                          GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH))
            return false;
        extra_len = GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH;
    } else if (config->has_extend_data) {
        if (config->extend_data_len > GB_BLE_EXTEND_DATA_MAX) return false;
        if (!is_id_string(config->extend_data, config->extend_data_len))
            return false;
        extra_len = config->extend_data_len;
    }
    size_t adv1_len = 1u + GB_BLE_ADV_FIXED_LEN + extra_len; /* type + data */
    if (adv1_len > 31u) return false;
    size_t total = 3u + 1u + adv1_len;
    if (total > GB_BLE_ADV_MAX_LEN || total > GB_BLE_ADV_MAX_DATA) return false;

    uint8_t ad0[3] = { 0x02u, GB_BLE_AD_TYPE_FLAGS, GB_BLE_ADV_FLAGS_LE_GENERAL };
    if (!gb_buf_append(out, ad0, sizeof(ad0))) return false;
    if (!gb_buf_append_byte(out, (uint8_t)adv1_len)) return false;
    if (!gb_buf_append_byte(out, GB_BLE_AD_TYPE_SERVICE_DATA_16)) return false;
    if (!gb_buf_append_u16_le(out, GB_BLE_SERVICE_UUID)) return false;
    if (!gb_buf_append_byte(out, config->version)) return false;
    if (!gb_buf_append(out, config->device_id, GB_BLE_DEVICE_ID_LENGTH))
        return false;
    if (!gb_buf_append(out, config->brand_id, GB_BLE_BRAND_ID_LENGTH))
        return false;
    if (!gb_buf_append(out, config->category_id, GB_BLE_CATEGORY_ID_LENGTH))
        return false;
    if (!gb_buf_append(out, config->description_code, GB_BLE_DESCRIPTION_CODE_LENGTH))
        return false;
    if (!gb_buf_append_u16_le(out, config->capability)) return false;
    if (has_pid) {
        if (!gb_buf_append(out, config->product_info_query_id,
                           GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH))
            return false;
    } else if (extra_len > 0) {
        if (!gb_buf_append(out, config->extend_data, extra_len)) return false;
    }
    return true;
}

bool gb_ble_adv_parse(const uint8_t *data, size_t len, gb_ble_adv_info *out)
{
    if (!data || !out) return false;
    memset(out, 0, sizeof(*out));
    if (len < 3u || len > GB_BLE_ADV_MAX_DATA) return false;
    bool has_flags = false;
    const uint8_t *service = NULL;
    size_t service_len = 0;
    size_t offset = 0;
    while (offset < len) {
        if (len - offset < 2u) return false;
        uint8_t ad_len = data[offset];
        if (ad_len < 1u || ad_len > len - offset - 1u) return false;
        uint8_t ad_type = data[offset + 1u];
        const uint8_t *ad_data = data + offset + 2u;
        size_t ad_data_len = (size_t)ad_len - 1u;
        if (ad_type == GB_BLE_AD_TYPE_FLAGS) {
            if (ad_data_len != 1u || ad_data[0] != GB_BLE_ADV_FLAGS_LE_GENERAL)
                return false;
            out->flags = ad_data[0];
            has_flags = true;
        } else if (ad_type == GB_BLE_AD_TYPE_SERVICE_DATA_16 && !service) {
            service = ad_data;
            service_len = ad_data_len;
        }
        offset += 1u + ad_len;
    }
    if (!has_flags || !service) return false;
    if (service_len < GB_BLE_ADV_FIXED_LEN) return false;
    uint16_t uuid = (uint16_t)(service[0] | ((uint16_t)service[1] << 8));
    if (uuid != GB_BLE_SERVICE_UUID) return false;
    const uint8_t *p = service + 2;
    out->version = *p++;
    memcpy(out->device_id, p, GB_BLE_DEVICE_ID_LENGTH);
    p += GB_BLE_DEVICE_ID_LENGTH;
    char brand = (char)*p++;
    char cat[GB_BLE_CATEGORY_ID_LENGTH];
    memcpy(cat, p, sizeof(cat));
    p += sizeof(cat);
    char desc[GB_BLE_DESCRIPTION_CODE_LENGTH];
    memcpy(desc, p, sizeof(desc));
    p += sizeof(desc);
    out->capability = (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
    p += 2;
    if (!is_id_string(&brand, 1) || !is_id_string(cat, sizeof(cat)) ||
        !is_id_string(desc, sizeof(desc)))
        return false;
    out->brand_id[0] = brand;
    out->brand_id[1] = '\0';
    memcpy(out->category_id, cat, sizeof(cat));
    out->category_id[sizeof(cat)] = '\0';
    memcpy(out->description_code, desc, sizeof(desc));
    out->description_code[sizeof(desc)] = '\0';
    size_t remaining = service_len - GB_BLE_ADV_FIXED_LEN;
    bool has_pid = (out->capability & GB_CAP_HAS_PRODUCT_INFO_QUERY_ID) != 0;
    size_t pos = 0;
    if (has_pid) {
        if (remaining < GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH) return false;
        if (!is_id_string((const char *)p, GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH))
            return false;
        out->has_product_info_query_id = true;
        memcpy(out->product_info_query_id, p, GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH);
        out->product_info_query_id[GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH] = '\0';
        p += GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH;
        remaining -= GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH;
        pos += GB_BLE_PRODUCT_INFO_QUERY_ID_LENGTH;
    }
    if (remaining > GB_BLE_EXTEND_DATA_MAX) return false;
    if (remaining > 0) {
        if (!is_id_string((const char *)p, remaining)) return false;
        out->has_extend_data = true;
        memcpy(out->extend_data, p, remaining);
        out->extend_data[remaining] = '\0';
        out->extend_data_len = remaining;
        pos += remaining;
    }
    (void)pos;
    return true;
}
