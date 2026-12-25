#ifndef GBCORE_GB_QR_H
#define GBCORE_GB_QR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Device capability bits (Part 1 8.1.1.1.4). */
#define GB_CAP_PRODUCT_PIN (1u << 0)
#define GB_CAP_CONFIG_PIN (1u << 1)
#define GB_CAP_CONFIG_SCANS_PRODUCT_QR (1u << 2)
#define GB_CAP_PRODUCT_SCANS_CONFIG_QR (1u << 3)
#define GB_CAP_NFC (1u << 4)
#define GB_CAP_STATIC_PASSCODE (1u << 5)
#define GB_CAP_LOCAL_CERTIFICATE (1u << 8)
#define GB_CAP_WLAN (1u << 9)
#define GB_CAP_HAS_PRODUCT_INFO_QUERY_ID (1u << 10)
#define GB_CAP_NOT_CONFIGURABLE (1u << 11)
#define GB_CAP_E1_REQUIRED (GB_CAP_CONFIG_SCANS_PRODUCT_QR | GB_CAP_STATIC_PASSCODE)
#define GB_CAP_SIMULATOR_DEFAULT \
    (GB_CAP_STATIC_PASSCODE | GB_CAP_CONFIG_SCANS_PRODUCT_QR | GB_CAP_WLAN | GB_CAP_HAS_PRODUCT_INFO_QUERY_ID)

/* Passcode sources */
#define GB_PASSCODE_STATIC 0x00u
#define GB_PASSCODE_PRODUCT_DYNAMIC_PIN 0x01u
#define GB_PASSCODE_CONFIG_DYNAMIC_PIN 0x02u
#define GB_PASSCODE_SCAN_PRODUCT_QR 0x03u
#define GB_PASSCODE_SCAN_CONFIG_QR 0x04u
#define GB_PASSCODE_NFC 0x05u
#define GB_PASSCODE_NO_OOB 0xFFu

#define GB_QR_MAX_LENGTH 128

typedef struct gb_qr {
    uint8_t did[11];
    char host[256];
    uint16_t port;
    char passcode[12];
    uint8_t passcode_source;

    bool has_capability;
    uint16_t capability;
    bool has_category_id;
    char category_id[3];
    bool has_category_code;
    uint8_t category_code[3];
    bool has_model_id;
    uint8_t model_id[65];
    size_t model_id_len;
    bool has_query_id;
    char query_id[65];
    bool has_type_urn;
    char type_urn[257];
    bool has_format_version;
    uint8_t format_version;
    bool has_vendor_id;
    uint8_t vendor_id[3];
    bool has_brand_id;
    char brand_id[2];
    bool has_description_code;
    uint8_t description_code[3];
    bool has_query_id_data;
    uint8_t query_id_data[33];
    size_t query_id_data_len;
    bool has_manufacturer_data;
    uint8_t manufacturer_data[256];
    size_t manufacturer_data_len;
    bool has_vendor_extension;
    char vendor_extension[130];
} gb_qr;

/* CRC16/IH (poly 0xD823, init 0xFFFF, xorout 0x4948), MSB-first. */
uint16_t gb_crc16_ih(const uint8_t *data, size_t len);

/* Encodes canonical Appendix E.1 `gb=<base64url>&m=v1.<base64url>`.
 * Fills vendorID from did[0..3], brand/description/query defaults when unset. */
bool gb_qr_encode(const gb_qr *qr, char *out, size_t out_cap);

/* Convenience constructor for a device configuration. */
bool gb_qr_encode_device(const uint8_t did[11], const char *host, uint16_t port,
                         const char *passcode, uint16_t capability,
                         const char *brand_id, const char *description_code,
                         const char *query_id, char *out, size_t out_cap);

/* Parses Appendix E.1 (standalone or HTTPS fragment), `gb://?...` and legacy
 * `gb-t-46456://add?v=1|2...` payloads. */
bool gb_qr_parse(const char *text, gb_qr *out);

bool gb_qr_connection_hint_encode(const uint8_t vendor_did[8], const char *host,
                                  uint16_t port, char *out, size_t out_cap);
bool gb_qr_connection_hint_decode(const char *extension, uint8_t vendor_did[8],
                                  char *host, size_t host_cap, uint16_t *port);

/* Validates a host string (1..255 chars, ASCII, no whitespace/control /?#@). */
bool gb_qr_validate_host(const char *host);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_QR_H */
