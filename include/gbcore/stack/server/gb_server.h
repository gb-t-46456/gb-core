#ifndef GBCORE_GB_SERVER_H
#define GBCORE_GB_SERVER_H

#include "gbcore/stack/codec/gb_codec.h"
#include "gbcore/stack/crypto/gb_crypto.h"
#include <gbcore/model/gb_model.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Opcodes (GB/T 46456 Part 1). */
#define GB_OP_PRODUCT_INFO_REQ 0x0Du
#define GB_OP_PRODUCT_INFO_RSP 0x0Eu
#define GB_OP_LOCAL_MODEL_REQ 0x0Fu
#define GB_OP_LOCAL_MODEL_RSP 0x10u
#define GB_OP_PBKDF_PARAM_REQ 0x11u
#define GB_OP_PBKDF_PARAM_RSP 0x12u
#define GB_OP_PAKE1 0x13u
#define GB_OP_PAKE2 0x14u
#define GB_OP_PAKE3 0x15u
#define GB_OP_PAKE_RESULT 0x16u
#define GB_OP_ATTEST_REQ 0x17u
#define GB_OP_ATTEST_RSP 0x18u
#define GB_OP_PROVISION_CONFIG 0x19u
#define GB_OP_PROVISION_RESULT 0x1Au
#define GB_OP_ASSOC_QUERY_REQ 0x21u
#define GB_OP_ASSOC_QUERY_RSP 0x22u
#define GB_OP_ASSOC_DELETE_REQ 0x23u
#define GB_OP_ASSOC_DELETE_RSP 0x24u
#define GB_OP_ASSOC_DELETE_NOTIFY 0x25u
#define GB_OP_SESSION_REQ 0x46u
#define GB_OP_SESSION_RSP 0x47u
#define GB_OP_SESSION_FINISH 0x48u
#define GB_OP_SESSION_CLOSE 0x49u
#define GB_OP_HEARTBEAT 0x4Au
#define GB_OP_NETCONFIG_REQ 0x4Fu
#define GB_OP_NETCONFIG_RSP 0x50u
#define GB_OP_NETCONFIG_RESULT 0x51u
#define GB_OP_PROPERTY_READ_REQ 0x58u
#define GB_OP_PROPERTY_READ_RSP 0x59u
#define GB_OP_PROPERTY_WRITE_REQ 0x5Au
#define GB_OP_PROPERTY_WRITE_RSP 0x5Bu
#define GB_OP_TIMED_PROPERTY_WRITE_REQ 0x5Cu
#define GB_OP_ACTION_INVOKE_REQ 0x5Du
#define GB_OP_ACTION_INVOKE_RSP 0x5Eu
#define GB_OP_TIMED_ACTION_INVOKE_REQ 0x5Fu
#define GB_OP_PROPERTY_REPORT 0x60u
#define GB_OP_EVENT_REPORT 0x61u
#define GB_OP_OTA_AVAILABLE_REQ 0x62u
#define GB_OP_OTA_AVAILABLE_RSP 0x63u
#define GB_OP_OTA_VERSION_REQ 0x64u
#define GB_OP_OTA_VERSION_RSP 0x65u
#define GB_OP_OTA_UPGRADE_REQ 0x66u
#define GB_OP_OTA_UPGRADE_RSP 0x67u
#define GB_OP_OTA_START_REQ 0x68u
#define GB_OP_OTA_START_RSP 0x69u
#define GB_OP_OTA_TRANSFER_REQ 0x6Au
#define GB_OP_OTA_TRANSFER_RSP 0x6Bu
#define GB_OP_OTA_PROGRESS_REPORT 0x6Cu
#define GB_OP_OTA_STATUS_REQ 0x6Du
#define GB_OP_OTA_STATUS_RSP 0x6Eu
#define GB_OP_UNSUPPORTED 0xFFu

/* Feedback codes */
#define GB_FEEDBACK_SUCCESS 0u
#define GB_FEEDBACK_UNAUTHORIZED 1u
#define GB_FEEDBACK_FORMAT_ERROR 2u
#define GB_FEEDBACK_PROPERTY_NOT_FOUND 3u
#define GB_FEEDBACK_ACTION_NOT_FOUND 4u
#define GB_FEEDBACK_PROPERTY_NOT_WRITABLE 5u
#define GB_FEEDBACK_PROPERTY_NOT_READABLE 6u
#define GB_FEEDBACK_TIMEOUT 7u
#define GB_FEEDBACK_REMOTE_CONTROL_INACTIVE 8u
#define GB_FEEDBACK_UNSUPPORTED 9u
#define GB_FEEDBACK_VALUE_OUT_OF_RANGE 10u
#define GB_FEEDBACK_PROGRAM_SELECTION_ERROR 11u
#define GB_FEEDBACK_CURRENT_MODE_UNSUPPORTED 12u
#define GB_FEEDBACK_RUNNING_CANNOT_EXECUTE 13u

/* Business return codes */
#define GB_RET_SUCCESS 0u
#define GB_RET_FAILURE 1u
#define GB_RET_PARTIAL_SUCCESS 11u
#define GB_RET_VALID_TIME_EXPIRED 12u
#define GB_RET_TIMED_VALIDATION_UNSUPPORTED 13u
#define GB_RET_TIME_NOT_SYNCHRONIZED 14u

/* Product info / local model query return codes */
#define GB_INFO_SUCCESS 0u
#define GB_INFO_MISSING_PARAM 11u
#define GB_INFO_VENDOR_NOT_FOUND 12u
#define GB_INFO_PRODUCT_NOT_FOUND 13u
#define GB_INFO_RESOURCE_NOT_FOUND 14u
#define GB_INFO_UNAUTHORIZED 15u
#define GB_INFO_SERVICE_UNAVAILABLE 16u
#define GB_INFO_INTERNAL_ERROR 17u
#define GB_INFO_TIMEOUT 18u
#define GB_INFO_NOT_SUPPORTED 19u
#define GB_INFO_PROFILE_NOT_FOUND 18u
#define GB_INFO_PROFILE_STORAGE_MISMATCH 19u
#define GB_INFO_BRIDGE_SUBNET_FAIL 20u
#define GB_INFO_PROFILE_OFFSET_ERROR 23u

/* Association error codes */
#define GB_ASSOC_SUCCESS 0x00u
#define GB_ASSOC_PARAM_INVALID 0x02u
#define GB_ASSOC_CERT_INVALID 0x0Bu
#define GB_ASSOC_PAKE_CONFIRM_FAILED 0x0Cu
#define GB_ASSOC_DECRYPT_FAILED 0x0Du
#define GB_ASSOC_ACL_FULL 0x0Eu
#define GB_ASSOC_CERT_NOT_FOUND 0x0Fu
#define GB_ASSOC_TIMEOUT 0x10u
#define GB_ASSOC_BUSY 0x12u
#define GB_ASSOC_WINDOW_CLOSED 0x13u
#define GB_ASSOC_ATTEMPTS_EXCEEDED 0x14u
#define GB_ASSOC_UNKNOWN 0xFFu

/* Session error codes */
#define GB_SESSION_ERR_LTK_NOT_FOUND 11u
#define GB_SESSION_ERR_AUTH_FAILED 12u
#define GB_SESSION_ERR_DECRYPT_FAILED 13u
#define GB_SESSION_ERR_EXPIRED 14u
#define GB_SESSION_ERR_USER_CLOSE 15u
#define GB_SESSION_ERR_BUSY 16u

/* Network configuration return / status codes (Part 1 §8.10.1 table). */
#define GB_NETCONFIG_SUCCESS 0u
#define GB_NETCONFIG_ERR_BAND_UNSUPPORTED 11u
#define GB_NETCONFIG_ERR_SCAN_NAME_NOT_FOUND 12u
#define GB_NETCONFIG_ERR_SCAN_UNKNOWN 13u
#define GB_NETCONFIG_ERR_ASSOC_UNREACHABLE 14u
#define GB_NETCONFIG_ERR_ASSOC_AUTH_FAIL 15u
#define GB_NETCONFIG_ERR_ASSOC_UNKNOWN 16u
#define GB_NETCONFIG_ERR_DHCP_TIMEOUT 17u
#define GB_NETCONFIG_ERR_DHCP_UNKNOWN 18u

/* Network configuration request field limits (Part 1 §8.10.2 TLV). */
#define GB_NETCONFIG_SSID_MAX 32u
#define GB_NETCONFIG_PASSWORD_MAX 64u

/* IF-12 OTA return / status codes (Part 1 §8.12.12). */
#define GB_OTA_SUCCESS 0u
#define GB_OTA_ERR_MISSING_PARAM 11u
#define GB_OTA_ERR_VENDOR_NOT_FOUND 12u
#define GB_OTA_ERR_PRODUCT_NOT_FOUND 13u
#define GB_OTA_ERR_RESOURCE_NOT_FOUND 14u
#define GB_OTA_ERR_UNAUTHORIZED 15u
#define GB_OTA_ERR_SERVICE_UNAVAILABLE 16u
#define GB_OTA_ERR_INTERNAL 17u
#define GB_OTA_ERR_REJECTED 18u
#define GB_OTA_ERR_JOB_NOT_FOUND 19u
#define GB_OTA_ERR_CONTEXT_MISMATCH 20u
#define GB_OTA_ERR_OFFSET_ERROR 21u
#define GB_OTA_ERR_PACKAGE_ERROR 22u
#define GB_OTA_ERR_VERSION_NOT_FOUND 23u
#define GB_OTA_ERR_NO_UPDATE 24u
#define GB_OTA_ERR_IN_PROGRESS 25u
#define GB_OTA_ERR_DEVICE_OFFLINE 26u
#define GB_OTA_ERR_BRIDGE_SUBNET_FAIL 27u
#define GB_OTA_ERR_LOW_BATTERY 28u
#define GB_OTA_ERR_INSUFFICIENT_STORAGE 29u
#define GB_OTA_ERR_HASH_MISMATCH 30u
#define GB_OTA_ERR_DOWNLOAD_FAIL 31u
#define GB_OTA_ERR_FLASH_WRITE_FAIL 32u
#define GB_OTA_ERR_VERIFY_FAIL 33u
#define GB_OTA_ERR_VERSION_INCOMPATIBLE 34u
#define GB_OTA_ERR_ABORTED 35u
#define GB_OTA_ERR_TIMEOUT 36u
#define GB_OTA_ERR_NOT_SUPPORTED 37u
#define GB_OTA_ERR_BUSY 38u

#define GB_OTA_HASH_ALG_SM3 1u
#define GB_OTA_HASH_ALG_SHA256 2u
#define GB_OTA_READY_NO 0u
#define GB_OTA_READY_NOW 1u
#define GB_OTA_READY_DELAY 2u
#define GB_OTA_STATUS_SUCCESS 0u
#define GB_OTA_STATUS_FAILED 1u
#define GB_OTA_PROGRESS_MAX 100u

#define GB_OTA_VERSION_MAX 64u
#define GB_OTA_URL_MAX 255u
#define GB_OTA_HASH_MAX 32u
#define GB_OTA_RELEASE_NOTE_MAX 255u
#define GB_OTA_EXTEND_MAX 255u
#define GB_OTA_REASON_MAX 255u

#define GB_ACL_PERMISSION_READ 1u
#define GB_ACL_PERMISSION_CONTROL 2u
#define GB_ACL_PERMISSION_ALL 3u

#define GB_SERVER_MAX_ACL_RECORDS 32u
#define GB_SERVER_MAX_SESSIONS 8u
#define GB_SERVER_MAX_PEERS 8u
#define GB_SERVER_MAX_ACTION_HANDLERS 16u

/* Peer bearer selectors. Zero-initialized peers are IP (UDP) peers. */
#define GB_PEER_BEARER_IP 0u
#define GB_PEER_BEARER_BLE 1u

typedef struct gb_peer {
    uint8_t address[16]; /* IPv4 in address[0..3], or IPv6 in address[0..15] */
    uint16_t port;
    bool is_ipv6;
    uint8_t bearer;      /* GB_PEER_BEARER_* */
    uint16_t handle;     /* BLE connection handle when bearer == BLE */
} gb_peer;

bool gb_peer_equal(const gb_peer *a, const gb_peer *b);
void gb_peer_format(const gb_peer *peer, char *out, size_t out_cap);
/* Fills `peer` as a BLE bearer peer for a GATT connection handle. */
void gb_peer_set_ble(gb_peer *peer, uint16_t conn_handle);

typedef struct gb_acl_record {
    uint8_t cfg_ltk_id[4];
    uint8_t ltk_id[4];
    uint8_t ltk[16];
    uint8_t permission;
    uint8_t ctr_id[8];
    uint8_t unit_id[11];
    uint8_t unit_name[16];
} gb_acl_record;

typedef struct gb_server_config {
    char name[64];
    uint8_t did[11];
    char category_id[3];        /* 2 ASCII chars + NUL */
    uint8_t category_code[3];
    char brand_id[2];           /* 1 ASCII char + NUL */
    char description_code[4];   /* 3 ASCII chars + NUL */
    uint8_t model_id[64];
    size_t model_id_len;
    char product_info_query_id[256];
    uint32_t heartbeat_period;
    uint8_t model_storage_type; /* 0 local, 1 cloud, 2 general, 3 both */
    uint8_t feature;
    uint16_t capability;
    uint16_t associated_capability;
    uint16_t port;
    uint8_t broadcast_version;
    char extend_data[128];
    char static_passcode[12];   /* 11 ASCII digits + NUL */
    char dynamic_passcode[12];
    bool has_dynamic_passcode;
    uint8_t pake_salt[32];
    size_t pake_salt_len;
    uint32_t pake_iterations;
    size_t max_acl_records;
    bool association_window_initially_open;
    uint32_t association_window_duration_sec;
    int32_t max_failed_attempts; /* <= 0 selects 20 (OOB) / 5 (no-OOB) */
    bool auto_report_changes;
    bool heartbeat_enabled;
    bool supports_timed_validation;
    /* BLE/SLE provisioning: 1 advertises support for NetConfigResult (0x51)
     * status reporting in NetConfigResp.StatusReport; 0 disconnects the
     * provisioning bearer and relies on LAN (mDNS) discovery instead. */
    bool netconfig_status_report;
    size_t max_model_size;
    const gb_credentials *credentials; /* non-owning, may be NULL */
    char type_urn[257];
} gb_server_config;

/* Fills a configuration with defaults: random DID, E.1.7 passcode and salt,
 * local storage, simulator capability mask, 600 s association window. */
void gb_server_config_init(gb_server_config *config);
/* Additionally derives categoryID/categoryCode/modelID/typeURN from the
 * generated GbProduct model metadata. */
void gb_server_config_init_from_product(gb_server_config *config,
                                        const GbProduct *product,
                                        const char *name);
/* Generates an 11-character E.1.7 passcode (out holds 12 bytes). */
void gb_server_generate_passcode(char out[12]);

typedef void (*gb_server_send_fn)(void *user, const gb_peer *to,
                                  const uint8_t *data, size_t len);

typedef enum gb_log_level {
    GB_LOG_DEBUG = 0,
    GB_LOG_INFO = 1,
    GB_LOG_WARNING = 2,
    GB_LOG_ERROR = 3
} gb_log_level;

typedef void (*gb_server_log_fn)(void *user, gb_log_level level,
                                 const char *category, const char *title,
                                 const char *detail, const char *peer_text);
typedef void (*gb_server_state_fn)(void *user);
typedef void (*gb_server_acl_fn)(void *user, const gb_acl_record *records, size_t count);

/* Action callback. `inputs` and `outputs` are aligned with the action
 * definition's input/output argument order. Non-NULL entries in `outputs`
 * replace the default/current output property values and are freed by the
 * server. Return GB_FEEDBACK_SUCCESS (0) or a feedback code. */
typedef uint16_t (*gb_action_handler_fn)(void *user, uint8_t service_iid,
                                         uint8_t action_iid,
                                         const gb_value *const *inputs,
                                         size_t input_count,
                                         gb_value **outputs,
                                         size_t output_count);

/* Property hooks. The getter returns an owned value (freed by the server) or
 * NULL to fall back to the stored model value; successful getter results are
 * synced into the model before reads, reports and event/action defaults.
 * The setter returns GB_FEEDBACK_SUCCESS (0) or a feedback code; it is invoked
 * only for remote property writes, after wire validation and before the model
 * is updated. Local gb_server_set_property() calls never invoke the setter. */
typedef gb_value *(*gb_property_getter_fn)(void *user, uint8_t service_iid,
                                           uint8_t property_iid);
typedef uint16_t (*gb_property_setter_fn)(void *user, uint8_t service_iid,
                                          uint8_t property_iid,
                                          const gb_value *value);

/* Network configuration request decoded from NetConfigReq (0x4F) TLV8.
 * Strings are NUL-terminated; vendor_data aliases the decoded request buffer
 * and is valid only during the callback (may be NULL/0). */
typedef struct gb_netconfig_request {
    char ssid[GB_NETCONFIG_SSID_MAX + 1];
    size_t ssid_len;
    char password[GB_NETCONFIG_PASSWORD_MAX + 1];
    size_t password_len;
    bool has_country;
    char country[3]; /* 2 uppercase ISO 3166-1 alpha-2 chars + NUL */
    bool has_bssid;
    uint8_t bssid[6];
    bool has_channel;
    uint16_t channel;
    const uint8_t *vendor_data;
    size_t vendor_data_len;
} gb_netconfig_request;

/* Network configuration callback. Invoked inside the encrypted session when
 * NetConfigReq (0x4F) passes TLV validation. Return GB_NETCONFIG_SUCCESS (0)
 * after accepting the credentials (the server replies NetConfigResp with
 * RetCode=0 and its StatusReport capability and the application starts
 * connecting), or a GB_NETCONFIG_* error code (the server replies
 * NetConfigResp with that RetCode and StatusReport=0). When no callback is
 * installed, the server replies GB_NETCONFIG_ERR_BAND_UNSUPPORTED (11). */
typedef uint8_t (*gb_server_netconfig_fn)(void *user, const gb_peer *from,
                                          const gb_netconfig_request *request);

/* IF-12 OTA upgrade command (0x66) decoded fields. All fields are optional in
 * the TLV8 request; `has_*` indicates presence. Strings are NUL-terminated. */
typedef struct gb_ota_upgrade_request {
    bool has_size;
    uint32_t size;
    bool has_hash;
    uint8_t hash[GB_OTA_HASH_MAX];
    size_t hash_len;
    bool has_hash_alg;
    uint8_t hash_alg;
    bool has_current_version;
    char current_version[GB_OTA_VERSION_MAX + 1];
    bool has_new_version;
    char new_version[GB_OTA_VERSION_MAX + 1];
    bool has_url;
    char url[GB_OTA_URL_MAX + 1];
    bool has_release_note;
    char release_note[GB_OTA_RELEASE_NOTE_MAX + 1];
    bool has_extend;
    uint8_t extend[GB_OTA_EXTEND_MAX];
    size_t extend_len;
} gb_ota_upgrade_request;

/* Decision returned by the upgrade_request callback when it returns
 * GB_OTA_SUCCESS (0). `upgrade_ready` is 0 (no), 1 (now; a JobID is
 * assigned) or 2 (delay). `reason` is optional (may be empty). */
typedef struct gb_ota_upgrade_decision {
    uint8_t upgrade_ready;
    uint32_t delay_seconds;
    char reason[GB_OTA_REASON_MAX + 1];
} gb_ota_upgrade_decision;

/* Current / historical OTA task state reported by 0x6E and maintained by the
 * server for accepted jobs. */
typedef struct gb_ota_status {
    bool has_task;
    uint32_t job_id;
    char new_version[GB_OTA_VERSION_MAX + 1];
    uint8_t progress; /* 0..100 */
    bool has_upgrade_status;
    uint8_t upgrade_status; /* 0 success, 1 failed */
    bool has_errno;
    uint16_t errno_code;
} gb_ota_status;

/* OTA platform callbacks (all optional except upgrade_request for 0x66).
 * - get_current_version: writes the running firmware version (<= 64 bytes)
 *   into `out`; used by OTA_VERSION_REQ (0x64).
 * - upgrade_request: evaluates an upgrade command (0x66). `job_id` is the
 *   server-generated non-zero task id that will be assigned if the callback
 *   returns GB_OTA_SUCCESS with decision->upgrade_ready == 1. The callback
 *   should return quickly (queue work to another task) and must not block the
 *   server loop. Return GB_OTA_SUCCESS or a GB_OTA_ERR_* code.
 * - query_status: fills the latest/historical task state. Return false when
 *   no task exists (server replies 0x6E with RetCode 19).
 * - available_result: invoked when the control unit answers a 0x62 report
 *   with 0x63 (matching transaction id). */
typedef bool (*gb_server_ota_version_fn)(void *user, char *out, size_t out_cap);
typedef uint8_t (*gb_server_ota_upgrade_fn)(void *user, uint32_t job_id,
                                            const gb_ota_upgrade_request *request,
                                            gb_ota_upgrade_decision *decision);
typedef bool (*gb_server_ota_status_fn)(void *user, gb_ota_status *status);
typedef void (*gb_server_ota_available_result_fn)(void *user, uint8_t ret_code);

typedef struct gb_server_ota_ops {
    gb_server_ota_version_fn get_current_version;
    gb_server_ota_upgrade_fn upgrade_request;
    gb_server_ota_status_fn query_status;
    gb_server_ota_available_result_fn available_result;
} gb_server_ota_ops;

typedef struct gb_server gb_server;

/* Low-level runtime construction and model hooks. Device applications do not
 * use these directly: define the device with model.json, generate code with
 * gb-device-generator and create the server through gb_device_create()
 * in gb_device.h (which returns the owned server via gb_device_server()).
 * These functions remain available for the gbdevice integration layer and
 * protocol tests. */
gb_server *gb_server_create(const gb_server_config *config,
                            const GbProduct *product,
                            void *user, gb_server_send_fn send);
void gb_server_destroy(gb_server *server);

const gb_server_config *gb_server_get_config(const gb_server *server);
/* Current value of a modeled property in the server runtime store. */
const gb_value *gb_server_get_property_value_const(const gb_server *server,
                                                   uint8_t service_iid,
                                                   uint8_t property_iid);

void gb_server_set_log_callback(gb_server *server, gb_server_log_fn fn, void *user);
void gb_server_set_state_callback(gb_server *server, gb_server_state_fn fn, void *user);
void gb_server_set_acl_callback(gb_server *server, gb_server_acl_fn fn, void *user);
bool gb_server_set_acl(gb_server *server, const gb_acl_record *records, size_t count);
size_t gb_server_acl_count(const gb_server *server);
const gb_acl_record *gb_server_acl_at(const gb_server *server, size_t index);
bool gb_server_set_action_handler(gb_server *server, uint8_t service_iid,
                                  uint8_t action_iid,
                                  gb_action_handler_fn handler, void *user);
void gb_server_set_property_hooks(gb_server *server,
                                  gb_property_getter_fn getter,
                                  gb_property_setter_fn setter, void *user);
void gb_server_set_netconfig_callback(gb_server *server,
                                      gb_server_netconfig_fn fn, void *user);
void gb_server_set_ota_callbacks(gb_server *server,
                                 const gb_server_ota_ops *ops, void *user);

/* IF-12 OTA device-initiated reports (path A).
 * report_available sends 0x62 (transactional request) to all active read
 * sessions and returns false when no session received it.
 * report_progress sends 0x6C progress to active read sessions; report_result
 * sends the final 0x6C (success => progress 100 + NewVersion; failure =>
 * UpgradeStatus=1 + Errno). Both update the server-side task state; if no
 * read session is connected the latest progress or final result is sent when
 * a read session is next established (0x62 is not queued). */
bool gb_server_ota_report_available(gb_server *server, bool has_update,
                                    const char *new_version,
                                    const char *release_note);
bool gb_server_ota_report_progress(gb_server *server, uint8_t progress);
bool gb_server_ota_report_result(gb_server *server, bool success,
                                 uint16_t errno_code, const char *new_version);
/* Restores persisted task/result state after boot without transmitting. */
void gb_server_ota_set_status(gb_server *server, const gb_ota_status *status);
bool gb_server_ota_get_status(const gb_server *server, gb_ota_status *status);

/* Datagram ingress (UDP adapter or test harness). */
void gb_server_handle_datagram(gb_server *server, const gb_peer *from,
                               const uint8_t *data, size_t len);

/* BLE GATT (STP, Part 1 §7.1.5) ingress. Each call delivers one complete
 * application-transport frame received on characteristic 0xFFF2. `att_mtu`
 * is the negotiated ATT MTU (0 or <23 is treated as the 23-byte default);
 * the BLE peer MSS is ATT_MTU - 7 (Part 1 table 7-1-13). Install a
 * gb_server_send_fn that dispatches GB_PEER_BEARER_BLE peers to GATT
 * notifications; every callback is one notification payload (a single
 * encoded transport frame). Call gb_server_ble_disconnected() when the GATT
 * connection drops to release the peer transport, half-open session and
 * sessions bound to that handle. */
void gb_server_handle_ble_frame(gb_server *server, uint16_t conn_handle,
                                uint16_t att_mtu, const uint8_t *data,
                                size_t len);
void gb_server_ble_disconnected(gb_server *server, uint16_t conn_handle);

/* Sends NetConfigResult (0x51) with StatusCode over the most recently active
 * encrypted non-IP (BLE/SLE) session, as required when NetConfigResp
 * StatusReport was 1. Returns false when no such session exists. */
bool gb_server_report_netconfig_result(gb_server *server, uint8_t status_code);
/* Advances all timers; call every ~10 ms with gb_platform_monotonic_ms(). */
void gb_server_tick(gb_server *server, uint64_t now_ms);

/* Association window control. */
void gb_server_open_association_window(gb_server *server, uint64_t now_ms,
                                       uint32_t duration_sec);
void gb_server_close_association_window(gb_server *server);
void gb_server_factory_reset(gb_server *server, uint64_t now_ms, bool open_window);

/* Low-level local property / event APIs used by gbdevice. Device
 * applications report state changes with gb_device_notify_property() and
 * generated event functions instead of calling these directly. */
bool gb_server_set_property(gb_server *server, uint8_t service_iid,
                            uint8_t property_iid, const gb_value *value,
                            bool report);
void gb_server_report_property(gb_server *server, uint8_t service_iid,
                               uint8_t property_iid);
/* Event argument values are aligned with the event definition's argument
 * order; NULL entries use the current property value. */
bool gb_server_emit_event(gb_server *server, uint8_t service_iid,
                          uint8_t event_iid, const gb_value *const *arguments);

typedef struct gb_server_snapshot {
    bool window_open;
    uint64_t window_deadline_ms;
    uint32_t failed_attempts;
    uint32_t max_failed_attempts;
    size_t acl_count;
    size_t session_count;
    bool time_synced;
    uint32_t current_utc;
} gb_server_snapshot;

void gb_server_snapshot_get(const gb_server *server, uint64_t now_ms,
                            gb_server_snapshot *out);

/* Encodes an Appendix E.1 pairing QR using the server identity and passcode. */
bool gb_server_encode_qr(const gb_server *server, const char *host, uint16_t port,
                         char *out, size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_SERVER_H */
