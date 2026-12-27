#ifndef GBCORE_GB_SERVER_INTERNAL_H
#define GBCORE_GB_SERVER_INTERNAL_H

#include "gbcore/stack/server/gb_server.h"
#include "gbcore/stack/qr/gb_qr.h"
#include "gbcore/stack/transport/gb_session.h"
#include "gbcore/stack/transport/gb_transport.h"

#include "../support/gb_runtime.h"

#define GB_SERVER_PENDING_ATTEST_REQ_MAX 128u
#define GB_SERVER_PENDING_ATTEST_RSP_MAX 4096u
#define GB_SERVER_PENDING_PROV_REQ_MAX 1024u
#define GB_SERVER_PENDING_PROV_RSP_MAX 128u
#define GB_SERVER_CACHED_REQ_MAX 1024u
#define GB_SERVER_CACHED_RSP_MAX 4096u
#define GB_SERVER_MODEL_RESP_OVERHEAD 200u

typedef struct gb_did_context {
    bool has_src;
    bool has_dst;
    uint8_t dst[GB_SESSION_DID_LENGTH];
} gb_did_context;

typedef struct gb_peer_context {
    bool in_use;
    gb_peer peer;
    gb_reliable_transport transport;
    bool has_model_transfer;
    uint32_t model_job_id;
    uint8_t model_sha[32];
    uint32_t *model_sent_offsets;
    size_t model_sent_count;
    size_t model_sent_cap;
} gb_peer_context;

typedef struct gb_cached_response {
    bool valid;
    gb_peer peer;
    uint8_t request[GB_SERVER_CACHED_REQ_MAX];
    size_t request_len;
    uint8_t response[GB_SERVER_CACHED_RSP_MAX];
    size_t response_len;
    uint64_t expires_ms;
} gb_cached_response;

typedef struct gb_pending_association {
    bool active;
    gb_peer peer;
    uint8_t request_payload[64];
    size_t request_len;
    uint8_t response_payload[128];
    size_t response_len;
    uint8_t init_random[32];
    uint8_t resp_random[32];
    uint8_t passcode_source;
    uint8_t has_params;
    uint8_t salt[32];
    size_t salt_len;
    uint32_t iterations;
    gb_spake2_verifier verifier;
    uint8_t context[32];
    gb_did_context reply_did;
    int phase; /* 0 awaiting Pake1, 1 awaiting Pake3, 2 attested */
    bool pake2_sent;
    bool has_round2;
    gb_spake2_responder round2;
    bool has_keys;
    uint8_t i2r_key[16];
    uint8_t r2i_key[16];
    uint8_t attest_challenge[16];
    bool pake_completed;
    bool attest_used;
    bool provision_used;
    bool has_last_attest_request;
    uint8_t last_attest_request[GB_SERVER_PENDING_ATTEST_REQ_MAX];
    size_t last_attest_request_len;
    uint8_t last_attest_response[GB_SERVER_PENDING_ATTEST_RSP_MAX];
    size_t last_attest_response_len;
    bool has_last_provision_request;
    uint8_t last_provision_request[GB_SERVER_PENDING_PROV_REQ_MAX];
    size_t last_provision_request_len;
    uint8_t last_provision_response[GB_SERVER_PENDING_PROV_RSP_MAX];
    size_t last_provision_response_len;
    uint64_t created_ms;
    uint64_t pake_deadline_ms;
} gb_pending_association;

typedef struct gb_pending_session {
    bool active;
    gb_peer peer;
    uint8_t ltk_id[4];
    uint8_t cfg_ltk_id[4];
    uint8_t permission;
    uint8_t unit_id[11];
    uint8_t unit_name[16];
    uint8_t c_pub_key[33];
    uint8_t c_pub_key_hmac[16];
    uint8_t tk[16];
    uint8_t sk[16];
    uint16_t local_session_id;
    uint64_t expires_ms;
    uint8_t cached_response[64];
    size_t cached_response_len;
} gb_pending_session;

typedef struct gb_session_state {
    bool active;
    bool closed;
    uint16_t local_session_id;
    uint16_t peer_session_id;
    gb_peer peer;
    uint8_t ltk_id[4];
    uint8_t permission;
    uint8_t unit_id[11];
    uint8_t unit_name[16];
    uint64_t created_ms;
    gb_session_cipher cipher;
    uint64_t last_activity_ms;
    uint32_t tx_msg_id;
    uint32_t rx_msg_id;
    gb_did_context outgoing_did;
} gb_session_state;

typedef struct gb_action_handler {
    bool in_use;
    uint8_t service_iid;
    uint8_t action_iid;
    gb_action_handler_fn fn;
    void *user;
} gb_action_handler;

typedef struct gb_ota_server_state {
    gb_server_ota_ops ops;
    void *ops_user;
    uint8_t next_txid;
    bool available_pending;
    uint8_t available_txid;
    bool has_task;
    uint32_t job_id;
    char new_version[GB_OTA_VERSION_MAX + 1];
    uint8_t progress;
    bool has_upgrade_status;
    uint8_t upgrade_status;
    bool has_errno;
    uint16_t errno_code;
    bool progress_pending;
    bool result_pending;
} gb_ota_server_state;

struct gb_server {
    gb_server_config config;
    const GbProduct *product;
    gb_runtime_model runtime_model;
    const gb_runtime_model *model_def;
    gb_runtime_store model;
    uint8_t *model_data;
    size_t model_data_len;

    void *user;
    gb_server_send_fn send;
    gb_server_log_fn log_fn;
    void *log_user;
    gb_server_state_fn state_fn;
    void *state_user;
    gb_server_acl_fn acl_fn;
    void *acl_user;
    gb_server_netconfig_fn netconfig_fn;
    void *netconfig_user;
    gb_ota_server_state ota;

    gb_peer_context peers[GB_SERVER_MAX_PEERS];
    gb_session_state sessions[GB_SERVER_MAX_SESSIONS];
    gb_pending_session pending_session;
    gb_pending_association association;
    gb_cached_response cached_attest;
    gb_cached_response cached_provision;
    gb_acl_record acl[GB_SERVER_MAX_ACL_RECORDS];
    size_t acl_count;
    gb_action_handler handlers[GB_SERVER_MAX_ACTION_HANDLERS];
    gb_property_getter_fn property_getter;
    gb_property_setter_fn property_setter;
    void *property_user;

    bool window_open;
    bool has_window_deadline;
    uint64_t window_deadline_ms;
    uint32_t failed_attempts;
    bool time_synced;
    uint32_t synced_utc;
    uint64_t sync_uptime_ms;
    bool shutting_down;
};

/* Logging / state / time / ACL persistence */
void gb_server_log(gb_server *server, gb_log_level level, const char *category,
                   const char *title, const char *detail, const gb_peer *peer);
void gb_server_notify_state(gb_server *server);
bool gb_server_current_utc(const gb_server *server, uint64_t now_ms, uint32_t *out);
bool gb_server_sync_utc(gb_server *server, uint32_t utc, uint64_t now_ms);
void gb_server_persist_acl(gb_server *server);

/* Transport / message routing */
gb_peer_context *gb_server_peer_context(gb_server *server, const gb_peer *peer);
bool gb_server_send_plain(gb_server *server, const gb_peer *to,
                          const gb_did_context *did_context,
                          const uint8_t *payload, size_t payload_len);
bool gb_server_send_encrypted(gb_server *server, gb_session_state *session,
                              const uint8_t *payload, size_t payload_len,
                              bool unreliable_only);
bool gb_server_send_response(gb_server *server, uint8_t opcode,
                             const uint8_t *data, size_t data_len,
                             const gb_did_context *reply_did,
                             gb_peer *peer, gb_session_state *session);
void gb_server_remove_session(gb_server *server, gb_session_state *session,
                              const char *reason);
void gb_server_remove_pending_session(gb_server *server, const char *reason);

/* Association helpers shared with other modules */
void gb_server_clear_pending_association(gb_server *server, const char *reason);
void gb_server_register_association_failure(gb_server *server, const char *reason);

/* Business TLV helpers */
bool gb_server_encode_business_tlv(gb_buf *out, uint16_t tag,
                                   const uint8_t *value, size_t value_len);
bool gb_server_encode_failure_tlv(gb_buf *out, uint16_t tag, uint16_t feedback);
bool gb_server_encode_value_wire(const gb_runtime_property *def,
                                 const gb_value *value, gb_buf *out);
/* Returns the live property value, invoking the getter hook when installed and
 * syncing valid getter results into the model. The returned value is owned by
 * the server model and remains valid until the next model mutation. */
const gb_value *gb_server_property_value(gb_server *server,
                                         const gb_runtime_property *def);
void gb_server_report_property_internal(gb_server *server,
                                        const gb_runtime_property *def);

/* Handlers */
void gb_server_handle_pbkdf_param_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer);
void gb_server_handle_pake1(gb_server *server, const uint8_t *data, size_t len,
                            const gb_did_context *reply_did, gb_peer *peer);
void gb_server_handle_pake3(gb_server *server, const uint8_t *data, size_t len,
                            const gb_did_context *reply_did, gb_peer *peer);
void gb_server_handle_attest_req(gb_server *server, const uint8_t *data,
                                 size_t len, const gb_did_context *reply_did,
                                 gb_peer *peer);
void gb_server_handle_provision_config(gb_server *server, const uint8_t *data,
                                       size_t len, const gb_did_context *reply_did,
                                       gb_peer *peer);

void gb_server_handle_session_req(gb_server *server, const uint8_t *data,
                                  size_t len, const gb_did_context *reply_did,
                                  gb_peer *peer);
void gb_server_handle_session_finish(gb_server *server, const uint8_t *data,
                                     size_t len, const gb_did_context *reply_did,
                                     gb_peer *peer);

void gb_server_handle_assoc_query(gb_server *server, const uint8_t *data,
                                  size_t len, const gb_did_context *reply_did,
                                  gb_peer *peer, gb_session_state *session);
void gb_server_handle_assoc_delete(gb_server *server, const uint8_t *data,
                                   size_t len, const gb_did_context *reply_did,
                                   gb_peer *peer, gb_session_state *session);

void gb_server_handle_product_info_req(gb_server *server, const uint8_t *data,
                                       size_t len, const gb_did_context *reply_did,
                                       gb_peer *peer, gb_session_state *session);
void gb_server_handle_local_model_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer, gb_session_state *session);

void gb_server_handle_property_read(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session);
void gb_server_handle_property_write(gb_server *server, const uint8_t *data,
                                     size_t len, const gb_did_context *reply_did,
                                     gb_peer *peer, gb_session_state *session);
void gb_server_handle_timed_property_write(gb_server *server, const uint8_t *data,
                                           size_t len, const gb_did_context *reply_did,
                                           gb_peer *peer, gb_session_state *session);
void gb_server_handle_action_invoke(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session);
void gb_server_handle_timed_action_invoke(gb_server *server, const uint8_t *data,
                                          size_t len, const gb_did_context *reply_did,
                                          gb_peer *peer, gb_session_state *session);
void gb_server_handle_netconfig_req(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session);

void gb_server_handle_ota_available_rsp(gb_server *server, const uint8_t *data,
                                        size_t len, const gb_did_context *reply_did,
                                        gb_peer *peer, gb_session_state *session);
void gb_server_handle_ota_version_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer, gb_session_state *session);
void gb_server_handle_ota_upgrade_req(gb_server *server, const uint8_t *data,
                                      size_t len, const gb_did_context *reply_did,
                                      gb_peer *peer, gb_session_state *session);
void gb_server_handle_ota_start_req(gb_server *server, const uint8_t *data,
                                    size_t len, const gb_did_context *reply_did,
                                    gb_peer *peer, gb_session_state *session);
void gb_server_handle_ota_transfer_req(gb_server *server, const uint8_t *data,
                                       size_t len, const gb_did_context *reply_did,
                                       gb_peer *peer, gb_session_state *session);
void gb_server_handle_ota_status_req(gb_server *server, const uint8_t *data,
                                     size_t len, const gb_did_context *reply_did,
                                     gb_peer *peer, gb_session_state *session);
void gb_server_ota_on_session_established(gb_server *server,
                                          gb_session_state *session);

#endif /* GBCORE_GB_SERVER_INTERNAL_H */
