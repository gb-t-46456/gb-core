#ifndef GBCORE_GB_CODEC_H
#define GBCORE_GB_CODEC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ */
/* Growable byte buffer                                                */
/* ------------------------------------------------------------------ */
typedef struct gb_buf {
    uint8_t *data;
    size_t len;
    size_t cap;
} gb_buf;

void gb_buf_init(gb_buf *buf);
void gb_buf_free(gb_buf *buf);
bool gb_buf_reserve(gb_buf *buf, size_t extra);
bool gb_buf_append(gb_buf *buf, const void *data, size_t len);
bool gb_buf_append_byte(gb_buf *buf, uint8_t value);
bool gb_buf_append_u16_le(gb_buf *buf, uint16_t value);
bool gb_buf_append_u16_be(gb_buf *buf, uint16_t value);
bool gb_buf_append_u32_le(gb_buf *buf, uint32_t value);
bool gb_buf_append_string(gb_buf *buf, const char *text);
void gb_buf_clear(gb_buf *buf);

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */
size_t gb_hex_encode(const uint8_t *data, size_t len, char *out, bool upper);
bool gb_hex_decode(const char *hex, uint8_t *out, size_t *out_len);
/* Standard base64 with '=' padding. Returns encoded length or 0 on error. */
size_t gb_base64_encode(const uint8_t *data, size_t len, char *out, bool url_safe, bool padding);
/* Strict base64url (no padding, canonical) decoding. */
bool gb_base64url_decode(const char *text, size_t text_len, uint8_t *out,
                         size_t out_cap, size_t *out_len);
int gb_base64_value(char c);
bool gb_utf8_valid(const uint8_t *data, size_t len);

/* ------------------------------------------------------------------ */
/* Variable length length encoding                                     */
/* ------------------------------------------------------------------ */
bool gb_var_length_encode(uint16_t length, uint8_t out[3], size_t *out_len);
bool gb_var_length_decode(const uint8_t *data, size_t len, size_t *offset,
                          uint16_t *value);

/* ------------------------------------------------------------------ */
/* TLV                                                                 */
/* ------------------------------------------------------------------ */
typedef struct gb_tlv_item {
    uint16_t tag;
    uint8_t *value;
    size_t length;
} gb_tlv_item;

typedef struct gb_tlv_list {
    gb_tlv_item *items;
    size_t count;
} gb_tlv_list;

void gb_tlv_list_init(gb_tlv_list *list);
void gb_tlv_list_free(gb_tlv_list *list);
/* Copies value bytes. */
bool gb_tlv_list_add(gb_tlv_list *list, uint16_t tag,
                     const uint8_t *value, size_t length);
/* Business TLV: u16 BE tag + var length + value. */
bool gb_tlv_encode(const gb_tlv_list *list, gb_buf *out);
bool gb_tlv_decode(const uint8_t *data, size_t len, gb_tlv_list *out);
/* Nested TLV: u8 tag + var length + value. */
bool gb_nested_tlv_encode(const gb_tlv_list *list, gb_buf *out);
bool gb_nested_tlv_decode(const uint8_t *data, size_t len, gb_tlv_list *out);
/* Classic TLV8: u8 tag + u8 length + value. */
bool gb_tlv8_encode(const gb_tlv_list *list, gb_buf *out);
bool gb_tlv8_decode(const uint8_t *data, size_t len, gb_tlv_list *out);

/* ------------------------------------------------------------------ */
/* Values                                                              */
/* ------------------------------------------------------------------ */
typedef enum gb_format {
    GB_FORMAT_BOOL = 0,
    GB_FORMAT_UINT8,
    GB_FORMAT_UINT16,
    GB_FORMAT_UINT32,
    GB_FORMAT_INT8,
    GB_FORMAT_INT16,
    GB_FORMAT_INT32,
    GB_FORMAT_SCALED16,
    GB_FORMAT_SCALED32,
    GB_FORMAT_STRING,
    GB_FORMAT_BITMASK8,
    GB_FORMAT_BITMASK16,
    GB_FORMAT_UINT8_ARRAY
} gb_format;

const char *gb_format_name(gb_format format);
bool gb_format_parse(const char *name, gb_format *out);
/* Expected wire length for fixed-size formats, 0 for variable ones. */
size_t gb_format_wire_length(gb_format format);

typedef enum gb_value_type {
    GB_VALUE_BOOL = 0,
    GB_VALUE_UNSIGNED,
    GB_VALUE_SIGNED,
    GB_VALUE_DOUBLE,
    GB_VALUE_STRING,
    GB_VALUE_BYTES,
    GB_VALUE_ARRAY,
    GB_VALUE_OBJECT
} gb_value_type;

typedef struct gb_value gb_value;

typedef struct gb_value_pair {
    char *key;
    gb_value *value;
} gb_value_pair;

struct gb_value {
    gb_value_type type;
    union {
        bool b;
        uint64_t u;
        int64_t i;
        double d;
        struct { uint8_t *data; size_t len; } bytes; /* also UTF-8 string */
        struct { gb_value **items; size_t count; } array;
        struct { gb_value_pair *pairs; size_t count; } object;
    } as;
};

gb_value *gb_value_new_bool(bool value);
gb_value *gb_value_new_unsigned(uint64_t value);
gb_value *gb_value_new_signed(int64_t value);
gb_value *gb_value_new_double(double value);
gb_value *gb_value_new_string(const char *text);
gb_value *gb_value_new_string_len(const uint8_t *data, size_t len);
gb_value *gb_value_new_bytes(const uint8_t *data, size_t len);
gb_value *gb_value_new_array(void);
gb_value *gb_value_new_object(void);
/* Takes ownership on success; frees item on failure. */
bool gb_value_array_push(gb_value *array, gb_value *item);
/* Takes ownership on success (replaces existing key); frees value on failure. */
bool gb_value_object_put(gb_value *object, const char *key, gb_value *value);
gb_value *gb_value_object_get(const gb_value *object, const char *key);
const char *gb_value_string(const gb_value *value, size_t *len);
gb_value *gb_value_clone(const gb_value *value);
void gb_value_free(gb_value *value);
bool gb_value_as_u64(const gb_value *value, uint64_t *out);
bool gb_value_as_i64(const gb_value *value, int64_t *out);
bool gb_value_as_double(const gb_value *value, double *out);

/* Wire value codec (Part 4). Returns false on type/range/encoding error. */
bool gb_value_encode_wire(const gb_value *value, gb_format format,
                          int8_t scale, gb_buf *out);
bool gb_value_decode_wire(const uint8_t *data, size_t len, gb_format format,
                          gb_value **out);
/* Strict decode: validates exact wire length, UTF-8 and optional maxLength. */
bool gb_value_decode_wire_strict(const uint8_t *data, size_t len,
                                 gb_format format, char *utf8_out,
                                 size_t utf8_cap, size_t *utf8_len);

/* Deterministic CBOR (Part 4 Appendix C). */
bool gb_cbor_encode(const gb_value *value, gb_buf *out);
bool gb_cbor_decode(const uint8_t *data, size_t len, gb_value **out);

/* ------------------------------------------------------------------ */
/* Appendix E.1.7 manual passcode                                      */
/* ------------------------------------------------------------------ */
bool gb_passcode_is_allowed_first10(const char *first10);
/* check digit 0..9, or -1 when invalid */
int gb_passcode_check_digit(const char *first10);
bool gb_passcode_is_valid(const char *value);
/* value must have at least 12 bytes; produces XXXX-XXX-XXXX */
bool gb_passcode_format(const char *value, char out[14]);

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_CODEC_H */
