#ifndef GBCORE_GB_RUNTIME_H
#define GBCORE_GB_RUNTIME_H

/* Internal runtime model view derived from a generated GbProduct tree.
 * The GbProduct (model/ layer) is the single source of truth for the device
 * model; this layer flattens it into compact descriptors used by the GB/T
 * 46456 server (validation, wire encoding, CBOR local model encoding). */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <gbcore/model/gb_model.h>
#include <gbcore/stack/codec/gb_codec.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct gb_runtime_value_entry {
    const gb_value *value;      /* optional; used for non-bitmap lists */
    int bit;                    /* >= 0 for bitmap entries, else -1 */
    const char *description_zh;
} gb_runtime_value_entry;

typedef struct gb_runtime_property {
    uint8_t iid;
    uint8_t service_iid;
    const char *type_urn;
    const char *description_zh;
    uint8_t access;
    gb_format format;
    const gb_runtime_value_entry *value_list;
    size_t value_list_count;
    const int64_t *value_range; /* min, max, optional step */
    size_t value_range_count;
    const char *unit;
    double scale;               /* coefficient, 0 = unscaled */
    int32_t max_length;         /* < 0 = absent */
} gb_runtime_property;

typedef struct gb_runtime_argument {
    const char *type_urn;
    uint8_t property_iid;
    bool has_property_iid;
} gb_runtime_argument;

typedef struct gb_runtime_action {
    uint8_t iid;
    uint8_t service_iid;
    const char *type_urn;
    const char *description_zh;
    const gb_runtime_argument *input;
    size_t input_count;
    const gb_runtime_argument *output;
    size_t output_count;
} gb_runtime_action;

typedef struct gb_runtime_event {
    uint8_t iid;
    uint8_t service_iid;
    const char *type_urn;
    const char *description_zh;
    const gb_runtime_argument *arguments;
    size_t argument_count;
} gb_runtime_event;

typedef struct gb_runtime_service {
    uint8_t iid;
    const char *type_urn;
    const char *description_zh;
    const gb_runtime_property *properties;
    size_t property_count;
    const gb_runtime_action *actions;
    size_t action_count;
    const gb_runtime_event *events;
    size_t event_count;
} gb_runtime_service;

typedef struct gb_runtime_model {
    const char *type_urn;
    const char *description_zh;
    const gb_runtime_service *services;
    size_t service_count;
    /* Owned allocations backing the flattened descriptors above. */
    void **owned;
    size_t owned_count;
    size_t owned_cap;
    gb_value **owned_values;
    size_t owned_value_count;
    size_t owned_value_cap;
} gb_runtime_model;

/* Optional initial values keyed by service/property iid. */
typedef struct gb_runtime_override {
    uint8_t service_iid;
    uint8_t property_iid;
    const gb_value *value;
} gb_runtime_override;

typedef struct gb_runtime_store {
    const gb_runtime_model *def;
    gb_value **values; /* parallel to gb_runtime_property_at() ordering */
    size_t value_count;
} gb_runtime_store;

/* Build a flattened runtime model from a generated GbProduct tree. */
bool gb_runtime_model_build(const GbProduct *product, gb_runtime_model *out);
void gb_runtime_model_free(gb_runtime_model *model);

/* Device type URN helpers: urn:gb-t-46456:device:<slug>:<codeHex>:... */
typedef struct gb_device_type_info {
    char slug[96];
    char code_hex[32];
    char category_id[3];
} gb_device_type_info;

bool gb_device_type_parse(const char *urn, gb_device_type_info *out);
void gb_device_type_model_id(const gb_device_type_info *info, uint8_t model_id[11]);
void gb_device_type_category_code(const gb_device_type_info *info, uint8_t out[3]);
void gb_default_model_id_for_category(const char *category_id, uint8_t model_id[11]);

/* Naming helpers */
void gb_naming_name(const char *urn, char *out, size_t cap);
bool gb_naming_type_code(const char *urn, uint16_t *out);
void gb_naming_camel_case(const char *text, char *out, size_t cap);
void gb_naming_upper_camel_case(const char *text, char *out, size_t cap);
void gb_naming_safe_name(const char *text, char *out, size_t cap);
/* Compare two URNs after stripping a trailing :vendor:model:version suffix. */
bool gb_urn_suffix_equal(const char *a, const char *b);

/* Model / store */
bool gb_runtime_store_init(const gb_runtime_model *def, gb_runtime_store *out);
bool gb_runtime_store_init_with_overrides(const gb_runtime_model *def,
                                          const gb_runtime_override *overrides,
                                          size_t override_count,
                                          gb_runtime_store *out);
void gb_runtime_store_free(gb_runtime_store *store);
void gb_runtime_store_reset_defaults(gb_runtime_store *store);

size_t gb_runtime_property_count(const gb_runtime_model *def);
/* Iterates properties sorted by service iid then property iid. */
const gb_runtime_property *gb_runtime_property_at(const gb_runtime_model *def, size_t index);
const gb_runtime_property *gb_runtime_find_property(const gb_runtime_model *def,
                                                    uint8_t service_iid, uint8_t property_iid);
const gb_runtime_property *gb_runtime_service_property_for_urn(const gb_runtime_service *service,
                                                               const char *urn);
const gb_runtime_property *gb_runtime_argument_property(const gb_runtime_service *service,
                                                        const gb_runtime_argument *argument);
const gb_runtime_action *gb_runtime_find_action(const gb_runtime_model *def,
                                                uint8_t service_iid, uint8_t action_iid);
const gb_runtime_event *gb_runtime_find_event(const gb_runtime_model *def,
                                              uint8_t service_iid, uint8_t event_iid);
const gb_runtime_service *gb_runtime_find_service(const gb_runtime_model *def, uint8_t service_iid);
size_t gb_runtime_find_property_index(const gb_runtime_model *def,
                                      uint8_t service_iid, uint8_t property_iid);

gb_value *gb_runtime_default_value(const gb_runtime_property *def);
bool gb_runtime_validate_property_value(const gb_runtime_property *def, const gb_value *value);
gb_value *gb_runtime_property_value(gb_runtime_store *store,
                                    uint8_t service_iid, uint8_t property_iid);
const gb_value *gb_runtime_property_value_const(const gb_runtime_store *store,
                                                uint8_t service_iid, uint8_t property_iid);
bool gb_runtime_set_property_value(gb_runtime_store *store,
                                   uint8_t service_iid, uint8_t property_iid,
                                   const gb_value *value, bool require_writable);
bool gb_runtime_encode_cbor(const gb_runtime_model *def,
                            const uint8_t *model_id, size_t model_id_len,
                            gb_buf *out);

/* Format helpers */
int gb_runtime_scale_decimals(const gb_runtime_property *def);
size_t gb_runtime_declared_wire_length(const gb_runtime_property *def);
/* Decode raw business wire value with length/UTF-8/maxLength/constraint checks.
 * Returns 0 on success, or a GB feedback code (formatError=2, valueOutOfRange=10). */
uint16_t gb_runtime_decode_wire_strict(const gb_runtime_property *def,
                                       const uint8_t *data, size_t len,
                                       gb_value **out);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_RUNTIME_H */
