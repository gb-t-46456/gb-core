#include "gbcore/stack/codec/gb_codec.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Buffer                                                              */
/* ------------------------------------------------------------------ */
void gb_buf_init(gb_buf *buf)
{
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

void gb_buf_free(gb_buf *buf)
{
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

bool gb_buf_reserve(gb_buf *buf, size_t extra)
{
    if (extra > SIZE_MAX - buf->len) return false;
    size_t need = buf->len + extra;
    if (need <= buf->cap) return true;
    size_t cap = buf->cap ? buf->cap : 64;
    while (cap < need) {
        if (cap > SIZE_MAX / 2) { cap = need; break; }
        cap *= 2;
    }
    uint8_t *p = (uint8_t *)realloc(buf->data, cap);
    if (!p) return false;
    buf->data = p;
    buf->cap = cap;
    return true;
}

bool gb_buf_append(gb_buf *buf, const void *data, size_t len)
{
    if (!gb_buf_reserve(buf, len)) return false;
    if (len) memcpy(buf->data + buf->len, data, len);
    buf->len += len;
    return true;
}

bool gb_buf_append_byte(gb_buf *buf, uint8_t value)
{
    if (!gb_buf_reserve(buf, 1)) return false;
    buf->data[buf->len++] = value;
    return true;
}

bool gb_buf_append_u16_le(gb_buf *buf, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) };
    return gb_buf_append(buf, b, sizeof(b));
}

bool gb_buf_append_u16_be(gb_buf *buf, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)(v >> 8), (uint8_t)v };
    return gb_buf_append(buf, b, sizeof(b));
}

bool gb_buf_append_u32_le(gb_buf *buf, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    return gb_buf_append(buf, b, sizeof(b));
}

bool gb_buf_append_string(gb_buf *buf, const char *text)
{
    return gb_buf_append(buf, text, strlen(text));
}

void gb_buf_clear(gb_buf *buf)
{
    buf->len = 0;
}

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */
static int hex_nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

size_t gb_hex_encode(const uint8_t *data, size_t len, char *out, bool upper)
{
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    for (size_t i = 0; i < len; i++) {
        out[i * 2] = digits[data[i] >> 4];
        out[i * 2 + 1] = digits[data[i] & 0x0F];
    }
    out[len * 2] = '\0';
    return len * 2;
}

bool gb_hex_decode(const char *hex, uint8_t *out, size_t *out_len)
{
    size_t n = strlen(hex);
    if (n % 2 != 0) return false;
    for (size_t i = 0; i < n / 2; i++) {
        int hi = hex_nibble(hex[i * 2]);
        int lo = hex_nibble(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        if (out) out[i] = (uint8_t)((hi << 4) | lo);
    }
    if (out_len) *out_len = n / 2;
    return true;
}

int gb_base64_value(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+' || c == '-') return 62;
    if (c == '/' || c == '_') return 63;
    return -1;
}

size_t gb_base64_encode(const uint8_t *data, size_t len, char *out,
                        bool url_safe, bool padding)
{
    const char *alphabet = url_safe
        ? "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"
        : "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0;
    size_t i = 0;
    while (i + 3 <= len) {
        uint32_t v = ((uint32_t)data[i] << 16) | ((uint32_t)data[i + 1] << 8) | data[i + 2];
        out[o++] = alphabet[(v >> 18) & 0x3F];
        out[o++] = alphabet[(v >> 12) & 0x3F];
        out[o++] = alphabet[(v >> 6) & 0x3F];
        out[o++] = alphabet[v & 0x3F];
        i += 3;
    }
    if (i < len) {
        uint32_t v = (uint32_t)data[i] << 16;
        int rem = (int)(len - i);
        if (rem == 2) v |= (uint32_t)data[i + 1] << 8;
        out[o++] = alphabet[(v >> 18) & 0x3F];
        out[o++] = alphabet[(v >> 12) & 0x3F];
        if (rem == 2) out[o++] = alphabet[(v >> 6) & 0x3F];
        else if (padding) out[o++] = '=';
        if (padding) out[o++] = '=';
    }
    out[o] = '\0';
    return o;
}

bool gb_base64url_decode(const char *text, size_t text_len, uint8_t *out,
                         size_t out_cap, size_t *out_len)
{
    if (text_len == 0 || text_len % 4 == 1) return false;
    for (size_t i = 0; i < text_len; i++) {
        char c = text[i];
        bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
                  (c >= 'a' && c <= 'z') || c == '-' || c == '_';
        if (!ok) return false;
    }
    size_t full = (text_len / 4) * 3;
    size_t rem = text_len % 4;
    size_t need = full + (rem == 2 ? 1 : (rem == 3 ? 2 : 0));
    if (need > out_cap) return false;
    size_t o = 0;
    size_t i = 0;
    while (i + 4 <= text_len) {
        int a = gb_base64_value(text[i]);
        int b = gb_base64_value(text[i + 1]);
        int c = gb_base64_value(text[i + 2]);
        int d = gb_base64_value(text[i + 3]);
        if (a < 0 || b < 0 || c < 0 || d < 0) return false;
        uint32_t v = ((uint32_t)a << 18) | ((uint32_t)b << 12) | ((uint32_t)c << 6) | (uint32_t)d;
        out[o++] = (uint8_t)(v >> 16);
        out[o++] = (uint8_t)(v >> 8);
        out[o++] = (uint8_t)v;
        i += 4;
    }
    if (rem == 2) {
        int a = gb_base64_value(text[i]);
        int b = gb_base64_value(text[i + 1]);
        if (a < 0 || b < 0) return false;
        if ((b & 0x0F) != 0) return false;
        out[o++] = (uint8_t)((a << 2) | (b >> 4));
    } else if (rem == 3) {
        int a = gb_base64_value(text[i]);
        int b = gb_base64_value(text[i + 1]);
        int c = gb_base64_value(text[i + 2]);
        if (a < 0 || b < 0 || c < 0) return false;
        if ((c & 0x03) != 0) return false;
        out[o++] = (uint8_t)((a << 2) | (b >> 4));
        out[o++] = (uint8_t)(((b & 0x0F) << 4) | (c >> 2));
    }
    *out_len = o;
    return true;
}

bool gb_utf8_valid(const uint8_t *data, size_t len)
{
    size_t i = 0;
    while (i < len) {
        uint8_t c = data[i];
        if (c < 0x80) { i++; continue; }
        size_t need;
        uint32_t cp;
        if ((c & 0xE0) == 0xC0) { need = 1; cp = (uint32_t)(c & 0x1F); }
        else if ((c & 0xF0) == 0xE0) { need = 2; cp = (uint32_t)(c & 0x0F); }
        else if ((c & 0xF8) == 0xF0) { need = 3; cp = (uint32_t)(c & 0x07); }
        else return false;
        for (size_t j = 1; j <= need; j++) {
            if (i + j >= len) return false;
            uint8_t cc = data[i + j];
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (uint32_t)(cc & 0x3F);
        }
        if (need == 1 && cp < 0x80) return false;
        if (need == 2 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) return false;
        if (need == 3 && (cp < 0x10000 || cp > 0x10FFFF)) return false;
        i += need + 1;
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* Variable length                                                     */
/* ------------------------------------------------------------------ */
bool gb_var_length_encode(uint16_t length, uint8_t out[3], size_t *out_len)
{
    if (length < 0x80) {
        out[0] = (uint8_t)length;
        *out_len = 1;
    } else if (length < 0x800) {
        out[0] = (uint8_t)(0xC0 | ((length >> 6) & 0x1F));
        out[1] = (uint8_t)(0x80 | (length & 0x3F));
        *out_len = 2;
    } else {
        out[0] = (uint8_t)(0xE0 | ((length >> 12) & 0x0F));
        out[1] = (uint8_t)(0x80 | ((length >> 6) & 0x3F));
        out[2] = (uint8_t)(0x80 | (length & 0x3F));
        *out_len = 3;
    }
    return true;
}

bool gb_var_length_decode(const uint8_t *data, size_t len, size_t *offset,
                          uint16_t *value)
{
    if (*offset >= len) return false;
    uint8_t first = data[(*offset)++];
    if ((first & 0x80) == 0) {
        *value = first;
        return true;
    }
    if ((first & 0xE0) == 0xC0) {
        if (*offset >= len) return false;
        uint8_t second = data[(*offset)++];
        if ((second & 0xC0) != 0x80) return false;
        *value = (uint16_t)(((uint16_t)(first & 0x1F) << 6) | (second & 0x3F));
        return true;
    }
    if ((first & 0xF0) == 0xE0) {
        if (*offset + 2 > len) return false;
        uint8_t second = data[(*offset)++];
        uint8_t third = data[(*offset)++];
        if ((second & 0xC0) != 0x80 || (third & 0xC0) != 0x80) return false;
        *value = (uint16_t)(((uint16_t)(first & 0x0F) << 12) |
                            ((uint16_t)(second & 0x3F) << 6) |
                            (third & 0x3F));
        return true;
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* TLV lists                                                           */
/* ------------------------------------------------------------------ */
void gb_tlv_list_init(gb_tlv_list *list)
{
    list->items = NULL;
    list->count = 0;
}

void gb_tlv_list_free(gb_tlv_list *list)
{
    for (size_t i = 0; i < list->count; i++) free(list->items[i].value);
    free(list->items);
    list->items = NULL;
    list->count = 0;
}

bool gb_tlv_list_add(gb_tlv_list *list, uint16_t tag,
                     const uint8_t *value, size_t length)
{
    gb_tlv_item *items = (gb_tlv_item *)realloc(list->items, (list->count + 1) * sizeof(*items));
    if (!items) return false;
    list->items = items;
    uint8_t *copy = NULL;
    if (length) {
        copy = (uint8_t *)malloc(length);
        if (!copy) return false;
        memcpy(copy, value, length);
    }
    list->items[list->count].tag = tag;
    list->items[list->count].value = copy;
    list->items[list->count].length = length;
    list->count++;
    return true;
}

static bool tlv_encode_generic(const gb_tlv_list *list, gb_buf *out, bool nested)
{
    for (size_t i = 0; i < list->count; i++) {
        const gb_tlv_item *item = &list->items[i];
        if (item->length > 0xFFFF) return false;
        uint8_t lenbuf[3];
        size_t lenlen = 0;
        gb_var_length_encode((uint16_t)item->length, lenbuf, &lenlen);
        if (nested) {
            if (item->tag > 0xFF) return false;
            if (!gb_buf_append_byte(out, (uint8_t)item->tag)) return false;
        } else {
            if (!gb_buf_append_u16_be(out, item->tag)) return false;
        }
        if (!gb_buf_append(out, lenbuf, lenlen)) return false;
        if (!gb_buf_append(out, item->value, item->length)) return false;
    }
    return true;
}

bool gb_tlv_encode(const gb_tlv_list *list, gb_buf *out)
{
    return tlv_encode_generic(list, out, false);
}

bool gb_nested_tlv_encode(const gb_tlv_list *list, gb_buf *out)
{
    return tlv_encode_generic(list, out, true);
}

static bool tlv_decode_generic(const uint8_t *data, size_t len, gb_tlv_list *out, bool nested)
{
    size_t off = 0;
    while (off < len) {
        uint16_t tag;
        if (nested) {
            tag = data[off++];
        } else {
            if (off + 2 > len) return false;
            tag = (uint16_t)(((uint16_t)data[off] << 8) | data[off + 1]);
            off += 2;
        }
        uint16_t length = 0;
        if (!gb_var_length_decode(data, len, &off, &length)) return false;
        if ((size_t)length > len - off) return false;
        if (!gb_tlv_list_add(out, tag, data + off, length)) return false;
        off += length;
    }
    return true;
}

bool gb_tlv_decode(const uint8_t *data, size_t len, gb_tlv_list *out)
{
    return tlv_decode_generic(data, len, out, false);
}

bool gb_nested_tlv_decode(const uint8_t *data, size_t len, gb_tlv_list *out)
{
    return tlv_decode_generic(data, len, out, true);
}

bool gb_tlv8_encode(const gb_tlv_list *list, gb_buf *out)
{
    for (size_t i = 0; i < list->count; i++) {
        const gb_tlv_item *item = &list->items[i];
        if (item->tag > 0xFF || item->length > 0xFF) return false;
        if (!gb_buf_append_byte(out, (uint8_t)item->tag)) return false;
        if (!gb_buf_append_byte(out, (uint8_t)item->length)) return false;
        if (!gb_buf_append(out, item->value, item->length)) return false;
    }
    return true;
}

bool gb_tlv8_decode(const uint8_t *data, size_t len, gb_tlv_list *out)
{
    size_t off = 0;
    while (off < len) {
        if (off + 2 > len) return false;
        uint8_t tag = data[off++];
        uint8_t length = data[off++];
        if ((size_t)length > len - off) return false;
        if (!gb_tlv_list_add(out, tag, data + off, length)) return false;
        off += length;
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* Values                                                              */
/* ------------------------------------------------------------------ */
const char *gb_format_name(gb_format format)
{
    switch (format) {
    case GB_FORMAT_BOOL: return "bool";
    case GB_FORMAT_UINT8: return "uint8";
    case GB_FORMAT_UINT16: return "uint16";
    case GB_FORMAT_UINT32: return "uint32";
    case GB_FORMAT_INT8: return "int8";
    case GB_FORMAT_INT16: return "int16";
    case GB_FORMAT_INT32: return "int32";
    case GB_FORMAT_SCALED16: return "scaled16";
    case GB_FORMAT_SCALED32: return "scaled32";
    case GB_FORMAT_STRING: return "string";
    case GB_FORMAT_BITMASK8: return "bitmask8";
    case GB_FORMAT_BITMASK16: return "bitmask16";
    case GB_FORMAT_UINT8_ARRAY: return "uint8[]";
    }
    return "unknown";
}

bool gb_format_parse(const char *name, gb_format *out)
{
    if (!name || !out) return false;
    for (int i = 0; i <= (int)GB_FORMAT_UINT8_ARRAY; i++) {
        if (strcmp(name, gb_format_name((gb_format)i)) == 0) {
            *out = (gb_format)i;
            return true;
        }
    }
    return false;
}

size_t gb_format_wire_length(gb_format format)
{
    switch (format) {
    case GB_FORMAT_BOOL: return 1;
    case GB_FORMAT_UINT8: return 1;
    case GB_FORMAT_UINT16: return 2;
    case GB_FORMAT_UINT32: return 4;
    case GB_FORMAT_INT8: return 1;
    case GB_FORMAT_INT16: return 2;
    case GB_FORMAT_INT32: return 4;
    case GB_FORMAT_SCALED16: return 3;
    case GB_FORMAT_SCALED32: return 5;
    case GB_FORMAT_STRING: return 0;
    case GB_FORMAT_BITMASK8: return 1;
    case GB_FORMAT_BITMASK16: return 2;
    case GB_FORMAT_UINT8_ARRAY: return 0;
    }
    return 0;
}

static gb_value *value_alloc(gb_value_type type)
{
    gb_value *v = (gb_value *)calloc(1, sizeof(*v));
    if (v) v->type = type;
    return v;
}

gb_value *gb_value_new_bool(bool value)
{
    gb_value *v = value_alloc(GB_VALUE_BOOL);
    if (v) v->as.b = value;
    return v;
}

gb_value *gb_value_new_unsigned(uint64_t value)
{
    gb_value *v = value_alloc(GB_VALUE_UNSIGNED);
    if (v) v->as.u = value;
    return v;
}

gb_value *gb_value_new_signed(int64_t value)
{
    gb_value *v = value_alloc(GB_VALUE_SIGNED);
    if (v) v->as.i = value;
    return v;
}

gb_value *gb_value_new_double(double value)
{
    gb_value *v = value_alloc(GB_VALUE_DOUBLE);
    if (v) v->as.d = value;
    return v;
}

gb_value *gb_value_new_string_len(const uint8_t *data, size_t len)
{
    gb_value *v = value_alloc(GB_VALUE_STRING);
    if (!v) return NULL;
    if (len) {
        v->as.bytes.data = (uint8_t *)malloc(len + 1);
        if (!v->as.bytes.data) { free(v); return NULL; }
        memcpy(v->as.bytes.data, data, len);
        v->as.bytes.data[len] = 0;
    } else {
        v->as.bytes.data = (uint8_t *)calloc(1, 1);
        if (!v->as.bytes.data) { free(v); return NULL; }
    }
    v->as.bytes.len = len;
    return v;
}

gb_value *gb_value_new_string(const char *text)
{
    if (!text) text = "";
    return gb_value_new_string_len((const uint8_t *)text, strlen(text));
}

gb_value *gb_value_new_bytes(const uint8_t *data, size_t len)
{
    gb_value *v = value_alloc(GB_VALUE_BYTES);
    if (!v) return NULL;
    if (len) {
        v->as.bytes.data = (uint8_t *)malloc(len);
        if (!v->as.bytes.data) { free(v); return NULL; }
        memcpy(v->as.bytes.data, data, len);
    }
    v->as.bytes.len = len;
    return v;
}

gb_value *gb_value_new_array(void)
{
    return value_alloc(GB_VALUE_ARRAY);
}

gb_value *gb_value_new_object(void)
{
    return value_alloc(GB_VALUE_OBJECT);
}

bool gb_value_array_push(gb_value *array, gb_value *item)
{
    if (!array || array->type != GB_VALUE_ARRAY || !item) {
        gb_value_free(item);
        return false;
    }
    size_t n = array->as.array.count;
    gb_value **items = (gb_value **)realloc(array->as.array.items, (n + 1) * sizeof(*items));
    if (!items) { gb_value_free(item); return false; }
    array->as.array.items = items;
    items[n] = item;
    array->as.array.count = n + 1;
    return true;
}

static char *string_dup(const char *s)
{
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (p) memcpy(p, s, n + 1);
    return p;
}

bool gb_value_object_put(gb_value *object, const char *key, gb_value *value)
{
    if (!object || object->type != GB_VALUE_OBJECT || !key || !value) {
        gb_value_free(value);
        return false;
    }
    for (size_t i = 0; i < object->as.object.count; i++) {
        if (strcmp(object->as.object.pairs[i].key, key) == 0) {
            gb_value_free(object->as.object.pairs[i].value);
            object->as.object.pairs[i].value = value;
            return true;
        }
    }
    size_t n = object->as.object.count;
    gb_value_pair *pairs = (gb_value_pair *)realloc(object->as.object.pairs, (n + 1) * sizeof(*pairs));
    if (!pairs) { gb_value_free(value); return false; }
    object->as.object.pairs = pairs;
    pairs[n].key = string_dup(key);
    if (!pairs[n].key) { gb_value_free(value); return false; }
    pairs[n].value = value;
    object->as.object.count = n + 1;
    return true;
}

gb_value *gb_value_object_get(const gb_value *object, const char *key)
{
    if (!object || object->type != GB_VALUE_OBJECT || !key) return NULL;
    for (size_t i = 0; i < object->as.object.count; i++) {
        if (strcmp(object->as.object.pairs[i].key, key) == 0) {
            return object->as.object.pairs[i].value;
        }
    }
    return NULL;
}

const char *gb_value_string(const gb_value *value, size_t *len)
{
    if (!value || value->type != GB_VALUE_STRING) return NULL;
    if (len) *len = value->as.bytes.len;
    return (const char *)value->as.bytes.data;
}

gb_value *gb_value_clone(const gb_value *value)
{
    if (!value) return NULL;
    switch (value->type) {
    case GB_VALUE_BOOL: return gb_value_new_bool(value->as.b);
    case GB_VALUE_UNSIGNED: return gb_value_new_unsigned(value->as.u);
    case GB_VALUE_SIGNED: return gb_value_new_signed(value->as.i);
    case GB_VALUE_DOUBLE: return gb_value_new_double(value->as.d);
    case GB_VALUE_STRING:
        return gb_value_new_string_len(value->as.bytes.data, value->as.bytes.len);
    case GB_VALUE_BYTES:
        return gb_value_new_bytes(value->as.bytes.data, value->as.bytes.len);
    case GB_VALUE_ARRAY: {
        gb_value *a = gb_value_new_array();
        if (!a) return NULL;
        for (size_t i = 0; i < value->as.array.count; i++) {
            gb_value *c = gb_value_clone(value->as.array.items[i]);
            if (!c || !gb_value_array_push(a, c)) { gb_value_free(a); return NULL; }
        }
        return a;
    }
    case GB_VALUE_OBJECT: {
        gb_value *o = gb_value_new_object();
        if (!o) return NULL;
        for (size_t i = 0; i < value->as.object.count; i++) {
            gb_value *c = gb_value_clone(value->as.object.pairs[i].value);
            if (!c || !gb_value_object_put(o, value->as.object.pairs[i].key, c)) {
                gb_value_free(o);
                return NULL;
            }
        }
        return o;
    }
    }
    return NULL;
}

void gb_value_free(gb_value *value)
{
    if (!value) return;
    switch (value->type) {
    case GB_VALUE_STRING:
    case GB_VALUE_BYTES:
        free(value->as.bytes.data);
        break;
    case GB_VALUE_ARRAY:
        for (size_t i = 0; i < value->as.array.count; i++) gb_value_free(value->as.array.items[i]);
        free(value->as.array.items);
        break;
    case GB_VALUE_OBJECT:
        for (size_t i = 0; i < value->as.object.count; i++) {
            free(value->as.object.pairs[i].key);
            gb_value_free(value->as.object.pairs[i].value);
        }
        free(value->as.object.pairs);
        break;
    default:
        break;
    }
    free(value);
}

bool gb_value_as_u64(const gb_value *value, uint64_t *out)
{
    if (!value || !out) return false;
    switch (value->type) {
    case GB_VALUE_UNSIGNED: *out = value->as.u; return true;
    case GB_VALUE_SIGNED:
        if (value->as.i < 0) return false;
        *out = (uint64_t)value->as.i;
        return true;
    case GB_VALUE_DOUBLE:
        if (value->as.d < 0 || value->as.d != floor(value->as.d)) return false;
        *out = (uint64_t)value->as.d;
        return true;
    case GB_VALUE_BOOL: *out = value->as.b ? 1 : 0; return true;
    default: return false;
    }
}

bool gb_value_as_i64(const gb_value *value, int64_t *out)
{
    if (!value || !out) return false;
    switch (value->type) {
    case GB_VALUE_UNSIGNED:
        if (value->as.u > (uint64_t)INT64_MAX) return false;
        *out = (int64_t)value->as.u;
        return true;
    case GB_VALUE_SIGNED: *out = value->as.i; return true;
    case GB_VALUE_DOUBLE:
        if (value->as.d != floor(value->as.d)) return false;
        *out = (int64_t)value->as.d;
        return true;
    case GB_VALUE_BOOL: *out = value->as.b ? 1 : 0; return true;
    default: return false;
    }
}

bool gb_value_as_double(const gb_value *value, double *out)
{
    if (!value || !out) return false;
    switch (value->type) {
    case GB_VALUE_UNSIGNED: *out = (double)value->as.u; return true;
    case GB_VALUE_SIGNED: *out = (double)value->as.i; return true;
    case GB_VALUE_DOUBLE: *out = value->as.d; return true;
    default: return false;
    }
}

/* ------------------------------------------------------------------ */
/* Wire value codec                                                    */
/* ------------------------------------------------------------------ */
bool gb_value_encode_wire(const gb_value *value, gb_format format,
                          int8_t scale, gb_buf *out)
{
    if (!value || !out) return false;
    uint64_t u = 0;
    int64_t i = 0;
    switch (format) {
    case GB_FORMAT_BOOL: {
        if (value->type == GB_VALUE_BOOL) u = value->as.b ? 1 : 0;
        else if (!gb_value_as_u64(value, &u)) return false;
        return gb_buf_append_byte(out, u != 0 ? 1 : 0);
    }
    case GB_FORMAT_UINT8:
    case GB_FORMAT_BITMASK8:
        if (!gb_value_as_u64(value, &u) || u > 0xFF) return false;
        return gb_buf_append_byte(out, (uint8_t)u);
    case GB_FORMAT_UINT16:
    case GB_FORMAT_BITMASK16:
        if (!gb_value_as_u64(value, &u) || u > 0xFFFF) return false;
        return gb_buf_append_u16_le(out, (uint16_t)u);
    case GB_FORMAT_UINT32:
        if (!gb_value_as_u64(value, &u) || u > 0xFFFFFFFFu) return false;
        return gb_buf_append_u32_le(out, (uint32_t)u);
    case GB_FORMAT_INT8:
        if (!gb_value_as_i64(value, &i) || i < INT8_MIN || i > INT8_MAX) return false;
        return gb_buf_append_byte(out, (uint8_t)(int8_t)i);
    case GB_FORMAT_INT16:
        if (!gb_value_as_i64(value, &i) || i < INT16_MIN || i > INT16_MAX) return false;
        return gb_buf_append_u16_le(out, (uint16_t)(int16_t)i);
    case GB_FORMAT_INT32:
        if (!gb_value_as_i64(value, &i) || i < INT32_MIN || i > INT32_MAX) return false;
        return gb_buf_append_u32_le(out, (uint32_t)(int32_t)i);
    case GB_FORMAT_SCALED16:
        if (!gb_value_as_i64(value, &i) || i < INT16_MIN || i > INT16_MAX) return false;
        if (!gb_buf_append_byte(out, (uint8_t)scale)) return false;
        return gb_buf_append_u16_le(out, (uint16_t)(int16_t)i);
    case GB_FORMAT_SCALED32:
        if (!gb_value_as_i64(value, &i) || i < INT32_MIN || i > INT32_MAX) return false;
        if (!gb_buf_append_byte(out, (uint8_t)scale)) return false;
        return gb_buf_append_u32_le(out, (uint32_t)(int32_t)i);
    case GB_FORMAT_STRING:
        if (value->type != GB_VALUE_STRING) return false;
        return gb_buf_append(out, value->as.bytes.data, value->as.bytes.len);
    case GB_FORMAT_UINT8_ARRAY:
        if (value->type == GB_VALUE_BYTES)
            return gb_buf_append(out, value->as.bytes.data, value->as.bytes.len);
        if (value->type == GB_VALUE_ARRAY) {
            for (size_t k = 0; k < value->as.array.count; k++) {
                uint64_t item = 0;
                if (!gb_value_as_u64(value->as.array.items[k], &item) || item > 0xFF)
                    return false;
                if (!gb_buf_append_byte(out, (uint8_t)item)) return false;
            }
            return true;
        }
        return false;
    }
    return false;
}

bool gb_value_decode_wire(const uint8_t *data, size_t len, gb_format format,
                          gb_value **out)
{
    if (!out) return false;
    *out = NULL;
    switch (format) {
    case GB_FORMAT_BOOL:
        if (len != 1) return false;
        *out = gb_value_new_bool(data[0] != 0);
        return *out != NULL;
    case GB_FORMAT_UINT8:
    case GB_FORMAT_BITMASK8:
        if (len != 1) return false;
        *out = gb_value_new_unsigned(data[0]);
        return *out != NULL;
    case GB_FORMAT_UINT16:
    case GB_FORMAT_BITMASK16:
        if (len != 2) return false;
        *out = gb_value_new_unsigned((uint64_t)data[0] | ((uint64_t)data[1] << 8));
        return *out != NULL;
    case GB_FORMAT_UINT32:
        if (len != 4) return false;
        *out = gb_value_new_unsigned((uint64_t)data[0] | ((uint64_t)data[1] << 8) |
                                     ((uint64_t)data[2] << 16) | ((uint64_t)data[3] << 24));
        return *out != NULL;
    case GB_FORMAT_INT8:
        if (len != 1) return false;
        *out = gb_value_new_signed((int8_t)data[0]);
        return *out != NULL;
    case GB_FORMAT_INT16:
        if (len != 2) return false;
        *out = gb_value_new_signed((int16_t)(uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8)));
        return *out != NULL;
    case GB_FORMAT_INT32:
        if (len != 4) return false;
        *out = gb_value_new_signed((int32_t)(uint32_t)((uint32_t)data[0] | ((uint32_t)data[1] << 8) |
                                                       ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24)));
        return *out != NULL;
    case GB_FORMAT_SCALED16:
        if (len != 3) return false;
        *out = gb_value_new_signed((int16_t)(uint16_t)((uint16_t)data[1] | ((uint16_t)data[2] << 8)));
        return *out != NULL;
    case GB_FORMAT_SCALED32:
        if (len != 5) return false;
        *out = gb_value_new_signed((int32_t)(uint32_t)((uint32_t)data[1] | ((uint32_t)data[2] << 8) |
                                                       ((uint32_t)data[3] << 16) | ((uint32_t)data[4] << 24)));
        return *out != NULL;
    case GB_FORMAT_STRING:
        *out = gb_value_new_string_len(data, len);
        return *out != NULL;
    case GB_FORMAT_UINT8_ARRAY:
        *out = gb_value_new_bytes(data, len);
        return *out != NULL;
    }
    return false;
}

bool gb_value_decode_wire_strict(const uint8_t *data, size_t len,
                                 gb_format format, char *utf8_out,
                                 size_t utf8_cap, size_t *utf8_len)
{
    size_t expected = gb_format_wire_length(format);
    if (expected != 0 && len != expected) return false;
    if (format == GB_FORMAT_STRING) {
        if (!gb_utf8_valid(data, len)) return false;
        if (utf8_out) {
            size_t copy = len < utf8_cap - 1 ? len : utf8_cap - 1;
            if (utf8_cap > 0) {
                memcpy(utf8_out, data, copy);
                utf8_out[copy] = '\0';
            }
        }
        if (utf8_len) *utf8_len = len;
    }
    gb_value *tmp = NULL;
    bool ok = gb_value_decode_wire(data, len, format, &tmp);
    gb_value_free(tmp);
    return ok;
}

/* ------------------------------------------------------------------ */
/* CBOR                                                                */
/* ------------------------------------------------------------------ */
static bool cbor_header(gb_buf *out, uint8_t major, uint64_t value)
{
    uint8_t prefix = (uint8_t)(major << 5);
    if (value < 24) {
        return gb_buf_append_byte(out, (uint8_t)(prefix | value));
    } else if (value <= 0xFF) {
        return gb_buf_append_byte(out, (uint8_t)(prefix | 24)) &&
               gb_buf_append_byte(out, (uint8_t)value);
    } else if (value <= 0xFFFF) {
        return gb_buf_append_byte(out, (uint8_t)(prefix | 25)) &&
               gb_buf_append_u16_be(out, (uint16_t)value);
    } else if (value <= 0xFFFFFFFFULL) {
        return gb_buf_append_byte(out, (uint8_t)(prefix | 26)) &&
               gb_buf_append_byte(out, (uint8_t)(value >> 24)) &&
               gb_buf_append_byte(out, (uint8_t)(value >> 16)) &&
               gb_buf_append_byte(out, (uint8_t)(value >> 8)) &&
               gb_buf_append_byte(out, (uint8_t)value);
    }
    if (!gb_buf_append_byte(out, (uint8_t)(prefix | 27))) return false;
    for (int shift = 56; shift >= 0; shift -= 8)
        if (!gb_buf_append_byte(out, (uint8_t)(value >> shift))) return false;
    return true;
}

static bool cbor_encode_value(const gb_value *value, gb_buf *out);

typedef struct key_ref {
    const char *key;
    uint64_t numeric;
    bool is_numeric;
} key_ref;

static int key_compare(const void *a, const void *b)
{
    const key_ref *ka = (const key_ref *)a;
    const key_ref *kb = (const key_ref *)b;
    if (ka->is_numeric != kb->is_numeric) return ka->is_numeric ? -1 : 1;
    if (ka->is_numeric) {
        if (ka->numeric < kb->numeric) return -1;
        if (ka->numeric > kb->numeric) return 1;
        return 0;
    }
    return strcmp(ka->key, kb->key);
}

static bool parse_decimal_u64(const char *s, uint64_t *out)
{
    if (!s || !*s) return false;
    uint64_t v = 0;
    for (const char *p = s; *p; p++) {
        if (*p < '0' || *p > '9') return false;
        uint64_t digit = (uint64_t)(*p - '0');
        if (v > (UINT64_MAX - digit) / 10) return false;
        v = v * 10 + digit;
    }
    *out = v;
    return true;
}

static bool cbor_encode_value(const gb_value *value, gb_buf *out)
{
    switch (value->type) {
    case GB_VALUE_BOOL:
        return gb_buf_append_byte(out, value->as.b ? 0xF5 : 0xF4);
    case GB_VALUE_UNSIGNED:
        return cbor_header(out, 0, value->as.u);
    case GB_VALUE_SIGNED:
        if (value->as.i >= 0) return cbor_header(out, 0, (uint64_t)value->as.i);
        return cbor_header(out, 1, (uint64_t)(-1 - value->as.i));
    case GB_VALUE_DOUBLE: {
        union { double d; uint64_t u; } conv;
        conv.d = value->as.d;
        if (!gb_buf_append_byte(out, 0xFB)) return false;
        for (int shift = 56; shift >= 0; shift -= 8)
            if (!gb_buf_append_byte(out, (uint8_t)(conv.u >> shift))) return false;
        return true;
    }
    case GB_VALUE_STRING:
        return cbor_header(out, 3, value->as.bytes.len) &&
               gb_buf_append(out, value->as.bytes.data, value->as.bytes.len);
    case GB_VALUE_BYTES:
        return cbor_header(out, 2, value->as.bytes.len) &&
               gb_buf_append(out, value->as.bytes.data, value->as.bytes.len);
    case GB_VALUE_ARRAY:
        if (!cbor_header(out, 4, value->as.array.count)) return false;
        for (size_t i = 0; i < value->as.array.count; i++) {
            if (!cbor_encode_value(value->as.array.items[i], out)) return false;
        }
        return true;
    case GB_VALUE_OBJECT: {
        size_t n = value->as.object.count;
        if (!cbor_header(out, 5, n)) return false;
        if (n == 0) return true;
        key_ref *keys = (key_ref *)calloc(n, sizeof(*keys));
        if (!keys) return false;
        for (size_t i = 0; i < n; i++) {
            keys[i].key = value->as.object.pairs[i].key;
            keys[i].is_numeric = parse_decimal_u64(keys[i].key, &keys[i].numeric);
        }
        qsort(keys, n, sizeof(*keys), key_compare);
        bool ok = true;
        for (size_t i = 0; i < n && ok; i++) {
            const gb_value *v = NULL;
            for (size_t j = 0; j < n; j++) {
                if (strcmp(value->as.object.pairs[j].key, keys[i].key) == 0) {
                    v = value->as.object.pairs[j].value;
                    break;
                }
            }
            if (keys[i].is_numeric) ok = cbor_header(out, 0, keys[i].numeric);
            else {
                size_t kl = strlen(keys[i].key);
                ok = cbor_header(out, 3, kl) &&
                     gb_buf_append(out, keys[i].key, kl);
            }
            if (ok) ok = cbor_encode_value(v, out);
        }
        free(keys);
        return ok;
    }
    }
    return false;
}

bool gb_cbor_encode(const gb_value *value, gb_buf *out)
{
    if (!value || !out) return false;
    return cbor_encode_value(value, out);
}

typedef struct cbor_cursor {
    const uint8_t *data;
    size_t len;
    size_t pos;
} cbor_cursor;

static bool cbor_read_count(cbor_cursor *c, uint8_t additional, uint64_t *out)
{
    if (additional < 24) { *out = additional; return true; }
    size_t n;
    switch (additional) {
    case 24: n = 1; break;
    case 25: n = 2; break;
    case 26: n = 4; break;
    case 27: n = 8; break;
    default: return false;
    }
    if (c->pos + n > c->len) return false;
    uint64_t v = 0;
    for (size_t i = 0; i < n; i++) v = (v << 8) | c->data[c->pos++];
    *out = v;
    return true;
}

static bool cbor_decode_item(cbor_cursor *c, gb_value **out, int depth)
{
    *out = NULL;
    if (depth > 32 || c->pos >= c->len) return false;
    uint8_t initial = c->data[c->pos++];
    uint8_t major = (uint8_t)(initial >> 5);
    uint8_t additional = (uint8_t)(initial & 0x1F);
    uint64_t count = 0;
    switch (major) {
    case 0:
        if (!cbor_read_count(c, additional, &count)) return false;
        *out = gb_value_new_unsigned(count);
        return *out != NULL;
    case 1:
        if (!cbor_read_count(c, additional, &count)) return false;
        *out = gb_value_new_signed((int64_t)(~count));
        return *out != NULL;
    case 2:
    case 3: {
        if (!cbor_read_count(c, additional, &count)) return false;
        if (count > c->len - c->pos) return false;
        if (major == 2) *out = gb_value_new_bytes(c->data + c->pos, (size_t)count);
        else *out = gb_value_new_string_len(c->data + c->pos, (size_t)count);
        c->pos += (size_t)count;
        return *out != NULL;
    }
    case 4: {
        if (!cbor_read_count(c, additional, &count)) return false;
        if (count > 100000) return false;
        gb_value *arr = gb_value_new_array();
        if (!arr) return false;
        for (uint64_t i = 0; i < count; i++) {
            gb_value *item = NULL;
            if (!cbor_decode_item(c, &item, depth + 1) || !gb_value_array_push(arr, item)) {
                gb_value_free(arr);
                return false;
            }
        }
        *out = arr;
        return true;
    }
    case 5: {
        if (!cbor_read_count(c, additional, &count)) return false;
        if (count > 100000) return false;
        gb_value *obj = gb_value_new_object();
        if (!obj) return false;
        for (uint64_t i = 0; i < count; i++) {
            gb_value *keyv = NULL;
            if (!cbor_decode_item(c, &keyv, depth + 1)) { gb_value_free(obj); return false; }
            char keybuf[32];
            const char *key = NULL;
            if (keyv->type == GB_VALUE_STRING) {
                key = gb_value_string(keyv, NULL);
            } else if (keyv->type == GB_VALUE_UNSIGNED) {
                snprintf(keybuf, sizeof(keybuf), "%llu", (unsigned long long)keyv->as.u);
                key = keybuf;
            } else if (keyv->type == GB_VALUE_SIGNED) {
                snprintf(keybuf, sizeof(keybuf), "%lld", (long long)keyv->as.i);
                key = keybuf;
            }
            gb_value *val = NULL;
            bool ok = key && cbor_decode_item(c, &val, depth + 1) &&
                      gb_value_object_put(obj, key, val);
            if (!ok) {
                gb_value_free(keyv);
                gb_value_free(obj);
                return false;
            }
            gb_value_free(keyv);
        }
        *out = obj;
        return true;
    }
    case 7:
        if (additional == 20) { *out = gb_value_new_bool(false); return *out != NULL; }
        if (additional == 21) { *out = gb_value_new_bool(true); return *out != NULL; }
        if (additional == 22 || additional == 23) {
            *out = gb_value_new_bool(false);
            return *out != NULL;
        }
        if (additional == 26 || additional == 27) {
            size_t n = additional == 26 ? 4 : 8;
            if (c->pos + n > c->len) return false;
            uint64_t bits = 0;
            for (size_t i = 0; i < n; i++) bits = (bits << 8) | c->data[c->pos++];
            double d;
            if (n == 4) {
                union { uint32_t u; float f; } conv;
                conv.u = (uint32_t)bits;
                d = (double)conv.f;
            } else {
                union { uint64_t u; double d; } conv;
                conv.u = bits;
                d = conv.d;
            }
            *out = gb_value_new_double(d);
            return *out != NULL;
        }
        return false;
    default:
        return false;
    }
}

bool gb_cbor_decode(const uint8_t *data, size_t len, gb_value **out)
{
    if (!out) return false;
    *out = NULL;
    cbor_cursor c = { data, len, 0 };
    gb_value *v = NULL;
    if (!cbor_decode_item(&c, &v, 0)) return false;
    if (c.pos != c.len) { gb_value_free(v); return false; }
    *out = v;
    return true;
}

/* ------------------------------------------------------------------ */
/* Manual passcode (Appendix E.1.7)                                    */
/* ------------------------------------------------------------------ */
bool gb_passcode_is_allowed_first10(const char *first10)
{
    if (!first10 || strlen(first10) != 10) return false;
    int values[10];
    for (int i = 0; i < 10; i++) {
        if (first10[i] < '0' || first10[i] > '9') return false;
        values[i] = first10[i] - '0';
    }
    bool all_same = true;
    bool increasing = true;
    bool decreasing = true;
    for (int i = 1; i < 10; i++) {
        if (values[i] != values[0]) all_same = false;
        int delta = values[i] - values[i - 1];
        if (delta != 1) increasing = false;
        if (delta != -1) decreasing = false;
    }
    return !all_same && !increasing && !decreasing;
}

int gb_passcode_check_digit(const char *first10)
{
    if (!gb_passcode_is_allowed_first10(first10)) return -1;
    int sum = 0;
    for (int i = 0; i < 10; i++) {
        int digit = first10[i] - '0';
        int weight = (i % 2 == 0) ? 1 : 2;
        int value = digit * weight;
        if (value > 9) value -= 9;
        sum += value;
    }
    return (10 - (sum % 10)) % 10;
}

bool gb_passcode_is_valid(const char *value)
{
    if (!value || strlen(value) != 11) return false;
    for (int i = 0; i < 11; i++)
        if (value[i] < '0' || value[i] > '9') return false;
    char first10[11];
    memcpy(first10, value, 10);
    first10[10] = '\0';
    int check = gb_passcode_check_digit(first10);
    return check >= 0 && value[10] - '0' == check;
}

bool gb_passcode_format(const char *value, char out[14])
{
    if (!value || strlen(value) != 11) return false;
    for (int i = 0; i < 11; i++)
        if (value[i] < '0' || value[i] > '9') return false;
    memcpy(out, value, 4);
    out[4] = '-';
    memcpy(out + 5, value + 4, 3);
    out[8] = '-';
    memcpy(out + 9, value + 7, 4);
    out[13] = '\0';
    return true;
}
