#ifndef GBCORE_GB_MODEL_H
#define GBCORE_GB_MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gbcore/gb_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GB_ACCESS_READ 0x01u
#define GB_ACCESS_WRITE 0x02u
#define GB_ACCESS_NOTIFY 0x04u
#define GB_ACCESS_ARGUMENT 0x08u

typedef struct gb_value_list_entry {
    const gb_value *value;      /* optional; used for non-bitmap lists */
    int bit;                    /* >= 0 for bitmap entries, else -1 */
    const char *description_zh;
} gb_value_list_entry;

typedef struct gb_property_def {
    uint8_t iid;
    uint8_t service_iid;
    const char *type_urn;
    const char *description_zh;
    uint8_t access;
    gb_format format;
    const gb_value_list_entry *value_list;
    size_t value_list_count;
    const int64_t *value_range; /* min, max, optional step */
    size_t value_range_count;
    const char *unit;
    double scale;               /* coefficient, 0 = unscaled */
    int32_t max_length;         /* < 0 = absent */
} gb_property_def;

typedef struct gb_argument_def {
    const char *type_urn;
} gb_argument_def;

typedef struct gb_action_def {
    uint8_t iid;
    uint8_t service_iid;
    const char *type_urn;
    const char *description_zh;
    const gb_argument_def *input;
    size_t input_count;
    const gb_argument_def *output;
    size_t output_count;
} gb_action_def;

typedef struct gb_event_def {
    uint8_t iid;
    uint8_t service_iid;
    const char *type_urn;
    const char *description_zh;
    const gb_argument_def *arguments;
    size_t argument_count;
} gb_event_def;

typedef struct gb_service_def {
    uint8_t iid;
    const char *type_urn;
    const char *description_zh;
    const gb_property_def *properties;
    size_t property_count;
    const gb_action_def *actions;
    size_t action_count;
    const gb_event_def *events;
    size_t event_count;
} gb_service_def;

typedef struct gb_model_def {
    const char *type_urn;
    const char *description_zh;
    const gb_service_def *services;
    size_t service_count;
} gb_model_def;

/* Optional initial values keyed by service/property iid. */
typedef struct gb_property_override {
    uint8_t service_iid;
    uint8_t property_iid;
    const gb_value *value;
} gb_property_override;

typedef struct gb_model_instance {
    const gb_model_def *def;
    gb_value **values; /* parallel to gb_model_property_at() ordering */
    size_t value_count;
} gb_model_instance;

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

/* Model / instance */
bool gb_model_instance_init(const gb_model_def *def, gb_model_instance *out);
bool gb_model_instance_init_with_overrides(const gb_model_def *def,
                                           const gb_property_override *overrides,
                                           size_t override_count,
                                           gb_model_instance *out);
void gb_model_instance_free(gb_model_instance *instance);
void gb_model_instance_reset_defaults(gb_model_instance *instance);

size_t gb_model_property_count(const gb_model_def *def);
/* Iterates properties sorted by service iid then property iid. */
const gb_property_def *gb_model_property_at(const gb_model_def *def, size_t index);
const gb_property_def *gb_model_find_property(const gb_model_def *def,
                                              uint8_t service_iid, uint8_t property_iid);
const gb_property_def *gb_service_property_for_urn(const gb_service_def *service,
                                                   const char *urn);
const gb_action_def *gb_model_find_action(const gb_model_def *def,
                                          uint8_t service_iid, uint8_t action_iid);
const gb_event_def *gb_model_find_event(const gb_model_def *def,
                                        uint8_t service_iid, uint8_t event_iid);
const gb_service_def *gb_model_find_service(const gb_model_def *def, uint8_t service_iid);
size_t gb_model_find_property_index(const gb_model_def *def,
                                    uint8_t service_iid, uint8_t property_iid);

gb_value *gb_model_default_value(const gb_property_def *def);
bool gb_model_validate_property_value(const gb_property_def *def, const gb_value *value);
gb_value *gb_model_property_value(gb_model_instance *instance,
                                  uint8_t service_iid, uint8_t property_iid);
const gb_value *gb_model_property_value_const(const gb_model_instance *instance,
                                              uint8_t service_iid, uint8_t property_iid);
bool gb_model_set_property_value(gb_model_instance *instance,
                                 uint8_t service_iid, uint8_t property_iid,
                                 const gb_value *value, bool require_writable);
bool gb_model_encode_cbor(const gb_model_def *def,
                          const uint8_t *model_id, size_t model_id_len,
                          gb_buf *out);

/* Format helpers */
int gb_property_scale_decimals(const gb_property_def *def);
size_t gb_property_declared_wire_length(const gb_property_def *def);
/* Decode raw business wire value with length/UTF-8/maxLength/constraint checks.
 * Returns 0 on success, or a GB feedback code (formatError=2, valueOutOfRange=10). */
uint16_t gb_model_decode_wire_strict(const gb_property_def *def,
                                     const uint8_t *data, size_t len,
                                     gb_value **out);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_MODEL_H */
