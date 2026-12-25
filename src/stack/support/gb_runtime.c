#include "gb_runtime.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void free_const(const void *p)
{
    free((void *)(uintptr_t)p);
}

/* ------------------------------------------------------------------ */
/* Device type URN / naming                                            */
/* ------------------------------------------------------------------ */
static int split_colons(const char *text, char parts[][64], int max_parts)
{
    int count = 0;
    const char *p = text;
    while (count < max_parts) {
        const char *colon = strchr(p, ':');
        size_t len = colon ? (size_t)(colon - p) : strlen(p);
        if (len >= 64) len = 63;
        memcpy(parts[count], p, len);
        parts[count][len] = '\0';
        count++;
        if (!colon) break;
        p = colon + 1;
    }
    return count;
}

bool gb_device_type_parse(const char *urn, gb_device_type_info *out)
{
    if (!urn || !out) return false;
    char parts[8][64];
    int n = split_colons(urn, parts, 8);
    if (n < 5 || strcmp(parts[0], "urn") != 0 || strcmp(parts[2], "device") != 0) return false;
    memset(out, 0, sizeof(*out));
    snprintf(out->slug, sizeof(out->slug), "%s", parts[3]);
    snprintf(out->code_hex, sizeof(out->code_hex), "%s", parts[4]);
    size_t len = strlen(out->code_hex);
    const char *hex = len >= 4 ? out->code_hex + len - 4 : out->code_hex;
    if (strlen(hex) == 4) {
        unsigned value = 0;
        bool ok = true;
        for (int i = 0; i < 4; i++) {
            char c = hex[i];
            int nib = -1;
            if (c >= '0' && c <= '9') nib = c - '0';
            else if (c >= 'a' && c <= 'f') nib = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') nib = c - 'A' + 10;
            if (nib < 0) { ok = false; break; }
            value = (value << 4) | (unsigned)nib;
        }
        if (ok) {
            unsigned high = (value >> 8) & 0xFFu;
            unsigned low = value & 0xFFu;
            if (high >= 0x20 && high <= 0x7E && low >= 0x20 && low <= 0x7E) {
                out->category_id[0] = (char)high;
                out->category_id[1] = (char)low;
            }
        }
    }
    if (out->category_id[0] == '\0') {
        out->category_id[0] = '0';
        out->category_id[1] = '0';
    }
    out->category_id[2] = '\0';
    return true;
}

void gb_device_type_model_id(const gb_device_type_info *info, uint8_t model_id[11])
{
    memset(model_id, 0, 11);
    model_id[0] = 0x00;
    model_id[1] = 'G';
    model_id[2] = 'B';
    model_id[3] = 'S';
    unsigned sum = 0;
    for (int i = 0; i < 2; i++) sum += (unsigned char)info->category_id[i];
    unsigned type_byte = ((unsigned char)info->category_id[0] + sum) & 0xFFu;
    model_id[4] = (uint8_t)type_byte;
    model_id[5] = 0x01;
    model_id[6] = 0x00;
    model_id[7] = 0x01;
    model_id[8] = 0x00;
    /* Remaining two bytes are zero (modelID is 11 bytes in configuration). */
}

void gb_device_type_category_code(const gb_device_type_info *info, uint8_t out[3])
{
    out[0] = 0x00;
    out[1] = (uint8_t)(info->category_id[0] ? info->category_id[0] : '0');
    out[2] = (uint8_t)(info->category_id[1] ? info->category_id[1] : '0');
}

void gb_default_model_id_for_category(const char *category_id, uint8_t model_id[11])
{
    memset(model_id, 0, 11);
    model_id[0] = 0x00;
    model_id[1] = 'G';
    model_id[2] = 'B';
    model_id[3] = 'S';
    model_id[4] = (uint8_t)(category_id && category_id[0] ? category_id[0] : '0');
    model_id[5] = 0x01;
    model_id[6] = 0x00;
    model_id[7] = 0x01;
    model_id[8] = 0x00;
}

void gb_naming_name(const char *urn, char *out, size_t cap)
{
    if (!urn || !out || cap == 0) return;
    char parts[8][64];
    int n = split_colons(urn, parts, 8);
    if (n >= 4) snprintf(out, cap, "%s", parts[3]);
    else snprintf(out, cap, "%s", urn);
}

bool gb_naming_type_code(const char *urn, uint16_t *out)
{
    if (!urn || !out) return false;
    char parts[8][64];
    int n = split_colons(urn, parts, 8);
    if (n < 5) return false;
    const char *hex = parts[4];
    if (!*hex) return false;
    uint32_t value = 0;
    for (const char *p = hex; *p; p++) {
        int nib = -1;
        if (*p >= '0' && *p <= '9') nib = *p - '0';
        else if (*p >= 'a' && *p <= 'f') nib = *p - 'a' + 10;
        else if (*p >= 'A' && *p <= 'F') nib = *p - 'A' + 10;
        if (nib < 0) return false;
        value = (value << 4) | (uint32_t)nib;
        if (value > 0xFFFFu) return false;
    }
    *out = (uint16_t)value;
    return true;
}

void gb_naming_camel_case(const char *text, char *out, size_t cap)
{
    if (!out || cap == 0) return;
    size_t o = 0;
    if (!text) { out[0] = '\0'; return; }
    bool word_start = true;
    bool first_word = true;
    size_t i = 0;
    while (text[i] && o + 1 < cap) {
        char c = text[i++];
        if (c == '-' || c == '_' || c == ' ') {
            word_start = !first_word || true;
            if (o > 0) word_start = true;
            continue;
        }
        if (first_word) {
            out[o++] = (char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        } else if (word_start) {
            out[o++] = (char)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
        } else {
            out[o++] = c;
        }
        word_start = false;
        if (o > 0) first_word = false;
    }
    out[o] = '\0';
}

void gb_naming_upper_camel_case(const char *text, char *out, size_t cap)
{
    if (!out || cap == 0) return;
    char tmp[128];
    gb_naming_camel_case(text, tmp, sizeof(tmp));
    if (tmp[0] >= 'a' && tmp[0] <= 'z') tmp[0] = (char)(tmp[0] - 'a' + 'A');
    snprintf(out, cap, "%s", tmp);
}

void gb_naming_safe_name(const char *text, char *out, size_t cap)
{
    if (!out || cap == 0) return;
    if (!text) { out[0] = '\0'; return; }
    size_t o = 0;
    for (size_t i = 0; text[i] && o + 1 < cap; i++)
        out[o++] = text[i] == ' ' ? '-' : text[i];
    out[o] = '\0';
}

static void urn_base(const char *urn, char *out, size_t cap)
{
    if (!out || cap == 0) return;
    if (!urn) { out[0] = '\0'; return; }
    int colons = 0;
    const char *end = NULL;
    for (const char *p = urn; *p; p++) {
        if (*p == ':') {
            colons++;
            if (colons == 5) { end = p; break; }
        }
    }
    size_t len = end ? (size_t)(end - urn) : strlen(urn);
    if (len >= cap) len = cap - 1;
    memcpy(out, urn, len);
    out[len] = '\0';
}

bool gb_urn_suffix_equal(const char *a, const char *b)
{
    char ba[160], bb[160];
    urn_base(a, ba, sizeof(ba));
    urn_base(b, bb, sizeof(bb));
    return strcmp(ba, bb) == 0;
}

/* ------------------------------------------------------------------ */
/* Model definition queries                                            */
/* ------------------------------------------------------------------ */
size_t gb_runtime_property_count(const gb_runtime_model *def)
{
    if (!def) return 0;
    size_t total = 0;
    for (size_t i = 0; i < def->service_count; i++) total += def->services[i].property_count;
    return total;
}

/* Ordering: service iid ascending, then property iid ascending. */
const gb_runtime_property *gb_runtime_property_at(const gb_runtime_model *def, size_t index)
{
    if (!def) return NULL;
    for (;;) {
        const gb_runtime_property *best = NULL;
        size_t best_rank = 0;
        /* Find the smallest property whose rank > current consumed count. */
        size_t remaining = index;
        /* Instead, iterate sorted services and walk properties sorted. */
        for (size_t si = 0; si < def->service_count; si++) {
            const gb_runtime_service *s = &def->services[si];
            for (size_t pi = 0; pi < s->property_count; pi++) {
                const gb_runtime_property *p = &s->properties[pi];
                /* Count how many properties precede p. */
                size_t rank = 0;
                for (size_t sj = 0; sj < def->service_count; sj++) {
                    const gb_runtime_service *t = &def->services[sj];
                    for (size_t pj = 0; pj < t->property_count; pj++) {
                        const gb_runtime_property *q = &t->properties[pj];
                        if (q->service_iid < p->service_iid ||
                            (q->service_iid == p->service_iid && q->iid < p->iid)) rank++;
                    }
                }
                if (rank == index) { best = p; best_rank = rank; (void)best_rank; return best; }
            }
        }
        (void)remaining;
        (void)best;
        return NULL;
    }
}

static const gb_runtime_property *find_property_in_service(const gb_runtime_service *s,
                                                       uint8_t property_iid)
{
    if (!s) return NULL;
    for (size_t i = 0; i < s->property_count; i++)
        if (s->properties[i].iid == property_iid) return &s->properties[i];
    return NULL;
}

const gb_runtime_property *gb_runtime_find_property(const gb_runtime_model *def,
                                              uint8_t service_iid, uint8_t property_iid)
{
    if (!def) return NULL;
    for (size_t si = 0; si < def->service_count; si++) {
        const gb_runtime_service *s = &def->services[si];
        if (s->iid != service_iid) continue;
        const gb_runtime_property *p = find_property_in_service(s, property_iid);
        if (p) return p;
        for (size_t i = 0; i < s->property_count; i++) {
            if (s->properties[i].iid == property_iid) return &s->properties[i];
        }
    }
    return NULL;
}

const gb_runtime_service *gb_runtime_find_service(const gb_runtime_model *def, uint8_t service_iid)
{
    if (!def) return NULL;
    for (size_t i = 0; i < def->service_count; i++)
        if (def->services[i].iid == service_iid) return &def->services[i];
    return NULL;
}

size_t gb_runtime_find_property_index(const gb_runtime_model *def,
                                    uint8_t service_iid, uint8_t property_iid)
{
    const gb_runtime_property *p = gb_runtime_find_property(def, service_iid, property_iid);
    if (!p) return SIZE_MAX;
    size_t n = gb_runtime_property_count(def);
    for (size_t i = 0; i < n; i++)
        if (gb_runtime_property_at(def, i) == p) return i;
    return SIZE_MAX;
}

const gb_runtime_property *gb_runtime_service_property_for_urn(const gb_runtime_service *service,
                                                   const char *urn)
{
    if (!service || !urn) return NULL;
    for (size_t i = 0; i < service->property_count; i++) {
        if (gb_urn_suffix_equal(service->properties[i].type_urn, urn))
            return &service->properties[i];
    }
    return NULL;
}

const gb_runtime_action *gb_runtime_find_action(const gb_runtime_model *def,
                                          uint8_t service_iid, uint8_t action_iid)
{
    const gb_runtime_service *s = gb_runtime_find_service(def, service_iid);
    if (!s) return NULL;
    for (size_t i = 0; i < s->action_count; i++)
        if (s->actions[i].iid == action_iid) return &s->actions[i];
    return NULL;
}

const gb_runtime_event *gb_runtime_find_event(const gb_runtime_model *def,
                                        uint8_t service_iid, uint8_t event_iid)
{
    const gb_runtime_service *s = gb_runtime_find_service(def, service_iid);
    if (!s) return NULL;
    for (size_t i = 0; i < s->event_count; i++)
        if (s->events[i].iid == event_iid) return &s->events[i];
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Validation / defaults / runtime                                     */
/* ------------------------------------------------------------------ */
static bool value_equal(const gb_value *a, const gb_value *b)
{
    if (!a || !b) return false;
    if (a->type != b->type) {
        /* Swift enum equality distinguishes unsigned/signed; keep strict. */
        return false;
    }
    switch (a->type) {
    case GB_VALUE_BOOL: return a->as.b == b->as.b;
    case GB_VALUE_UNSIGNED: return a->as.u == b->as.u;
    case GB_VALUE_SIGNED: return a->as.i == b->as.i;
    case GB_VALUE_DOUBLE: return a->as.d == b->as.d;
    case GB_VALUE_STRING:
    case GB_VALUE_BYTES:
        return a->as.bytes.len == b->as.bytes.len &&
               memcmp(a->as.bytes.data, b->as.bytes.data, a->as.bytes.len) == 0;
    case GB_VALUE_ARRAY:
        if (a->as.array.count != b->as.array.count) return false;
        for (size_t i = 0; i < a->as.array.count; i++)
            if (!value_equal(a->as.array.items[i], b->as.array.items[i])) return false;
        return true;
    case GB_VALUE_OBJECT:
        if (a->as.object.count != b->as.object.count) return false;
        for (size_t i = 0; i < a->as.object.count; i++) {
            gb_value *bv = gb_value_object_get(b, a->as.object.pairs[i].key);
            if (!bv || !value_equal(a->as.object.pairs[i].value, bv)) return false;
        }
        return true;
    }
    return false;
}

static bool constraint_validate(const gb_runtime_property *def, const gb_value *value)
{
    if (def->value_list && def->value_list_count > 0) {
        if (def->format == GB_FORMAT_BITMASK8 || def->format == GB_FORMAT_BITMASK16) {
            uint64_t raw = 0;
            if (!gb_value_as_u64(value, &raw)) return false;
            uint64_t defined = 0;
            for (size_t i = 0; i < def->value_list_count; i++) {
                const gb_runtime_value_entry *e = &def->value_list[i];
                if (e->bit >= 0 && e->bit < 64) defined |= (1ULL << e->bit);
                else if (e->value) {
                    uint64_t v = 0;
                    if (gb_value_as_u64(e->value, &v) && v < 64) defined |= (1ULL << v);
                }
            }
            return (raw & ~defined) == 0;
        }
        if (value_equal(value, NULL)) return false;
        for (size_t i = 0; i < def->value_list_count; i++) {
            const gb_runtime_value_entry *e = &def->value_list[i];
            if (e->value && value_equal(value, e->value)) return true;
            if (!e->value && e->bit >= 0) {
                gb_value tmp;
                memset(&tmp, 0, sizeof(tmp));
                tmp.type = GB_VALUE_UNSIGNED;
                tmp.as.u = (uint64_t)e->bit;
                if (value_equal(value, &tmp)) return true;
            }
        }
        return false;
    }
    if (def->value_range && def->value_range_count >= 2) {
        int64_t raw = 0;
        if (!gb_value_as_i64(value, &raw)) return false;
        int64_t min = def->value_range[0];
        int64_t max = def->value_range[1];
        if (raw < min || raw > max) return false;
        if (def->value_range_count >= 3 && def->value_range[2] > 0) {
            int64_t step = def->value_range[2];
            return ((raw - min) % step) == 0;
        }
    }
    return true;
}

bool gb_runtime_validate_property_value(const gb_runtime_property *def, const gb_value *value)
{
    if (!def || !value) return false;
    bool ok = false;
    switch (def->format) {
    case GB_FORMAT_BOOL:
        ok = value->type == GB_VALUE_BOOL;
        break;
    case GB_FORMAT_UINT8:
    case GB_FORMAT_BITMASK8: {
        uint64_t v = 0;
        ok = gb_value_as_u64(value, &v) && v <= UINT8_MAX;
        break;
    }
    case GB_FORMAT_UINT16:
    case GB_FORMAT_BITMASK16: {
        uint64_t v = 0;
        ok = gb_value_as_u64(value, &v) && v <= UINT16_MAX;
        break;
    }
    case GB_FORMAT_UINT32: {
        uint64_t v = 0;
        ok = gb_value_as_u64(value, &v) && v <= UINT32_MAX;
        break;
    }
    case GB_FORMAT_INT8: {
        int64_t v = 0;
        ok = gb_value_as_i64(value, &v) && v >= INT8_MIN && v <= INT8_MAX;
        break;
    }
    case GB_FORMAT_INT16:
    case GB_FORMAT_SCALED16: {
        int64_t v = 0;
        ok = gb_value_as_i64(value, &v) && v >= INT16_MIN && v <= INT16_MAX;
        break;
    }
    case GB_FORMAT_INT32:
    case GB_FORMAT_SCALED32: {
        int64_t v = 0;
        ok = gb_value_as_i64(value, &v) && v >= INT32_MIN && v <= INT32_MAX;
        break;
    }
    case GB_FORMAT_STRING:
        if (value->type == GB_VALUE_STRING) {
            ok = gb_utf8_valid(value->as.bytes.data, value->as.bytes.len);
            if (ok && def->max_length >= 0 && value->as.bytes.len > (size_t)def->max_length)
                ok = false;
        }
        break;
    case GB_FORMAT_UINT8_ARRAY:
        if (value->type == GB_VALUE_BYTES) ok = true;
        else if (value->type == GB_VALUE_ARRAY) {
            ok = true;
            for (size_t i = 0; i < value->as.array.count && ok; i++) {
                uint64_t v = 0;
                ok = gb_value_as_u64(value->as.array.items[i], &v) && v <= 0xFF;
            }
        }
        break;
    }
    if (!ok) return false;
    return constraint_validate(def, value);
}

gb_value *gb_runtime_default_value(const gb_runtime_property *def)
{
    if (!def) return NULL;
    switch (def->format) {
    case GB_FORMAT_BOOL:
        return gb_value_new_bool(false);
    case GB_FORMAT_UINT8:
    case GB_FORMAT_UINT16:
    case GB_FORMAT_UINT32:
    case GB_FORMAT_BITMASK8:
    case GB_FORMAT_BITMASK16:
        if (def->value_range && def->value_range_count >= 1 && def->value_range[0] >= 0)
            return gb_value_new_unsigned((uint64_t)def->value_range[0]);
        return gb_value_new_unsigned(0);
    case GB_FORMAT_INT8:
    case GB_FORMAT_INT16:
    case GB_FORMAT_INT32:
    case GB_FORMAT_SCALED16:
    case GB_FORMAT_SCALED32:
        if (def->value_range && def->value_range_count >= 1)
            return gb_value_new_signed(def->value_range[0]);
        return gb_value_new_signed(0);
    case GB_FORMAT_STRING:
        if (def->type_urn && strstr(def->type_urn, "firm-version"))
            return gb_value_new_string("1.0.0");
        if (def->type_urn && strstr(def->type_urn, "model"))
            return gb_value_new_string("GB-SIM");
        return gb_value_new_string("");
    case GB_FORMAT_UINT8_ARRAY:
        return gb_value_new_bytes((const uint8_t *)"", 0);
    }
    return NULL;
}

bool gb_runtime_store_init_with_overrides(const gb_runtime_model *def,
                                           const gb_runtime_override *overrides,
                                           size_t override_count,
                                           gb_runtime_store *out)
{
    if (!def || !out) return false;
    memset(out, 0, sizeof(*out));
    size_t count = gb_runtime_property_count(def);
    out->values = count ? (gb_value **)calloc(count, sizeof(*out->values)) : NULL;
    if (count && !out->values) return false;
    out->def = def;
    out->value_count = count;
    for (size_t i = 0; i < count; i++) {
        const gb_runtime_property *p = gb_runtime_property_at(def, i);
        gb_value *v = gb_runtime_default_value(p);
        if (!v) { gb_runtime_store_free(out); return false; }
        out->values[i] = v;
    }
    for (size_t i = 0; overrides && i < override_count; i++) {
        for (size_t k = 0; k < count; k++) {
            const gb_runtime_property *p = gb_runtime_property_at(def, k);
            if (p->service_iid == overrides[i].service_iid &&
                p->iid == overrides[i].property_iid) {
                gb_value *copy = gb_value_clone(overrides[i].value);
                if (!copy) { gb_runtime_store_free(out); return false; }
                gb_value_free(out->values[k]);
                out->values[k] = copy;
                break;
            }
        }
    }
    return true;
}

bool gb_runtime_store_init(const gb_runtime_model *def, gb_runtime_store *out)
{
    return gb_runtime_store_init_with_overrides(def, NULL, 0, out);
}

void gb_runtime_store_free(gb_runtime_store *instance)
{
    if (!instance) return;
    for (size_t i = 0; i < instance->value_count; i++) gb_value_free(instance->values[i]);
    free(instance->values);
    instance->values = NULL;
    instance->value_count = 0;
    instance->def = NULL;
}

void gb_runtime_store_reset_defaults(gb_runtime_store *instance)
{
    if (!instance || !instance->def) return;
    for (size_t i = 0; i < instance->value_count; i++) {
        const gb_runtime_property *p = gb_runtime_property_at(instance->def, i);
        gb_value *v = gb_runtime_default_value(p);
        if (v) {
            gb_value_free(instance->values[i]);
            instance->values[i] = v;
        }
    }
}

gb_value *gb_runtime_property_value(gb_runtime_store *instance,
                                  uint8_t service_iid, uint8_t property_iid)
{
    if (!instance || !instance->def) return NULL;
    size_t idx = gb_runtime_find_property_index(instance->def, service_iid, property_iid);
    if (idx == SIZE_MAX || idx >= instance->value_count) return NULL;
    return instance->values[idx];
}

const gb_value *gb_runtime_property_value_const(const gb_runtime_store *instance,
                                              uint8_t service_iid, uint8_t property_iid)
{
    if (!instance || !instance->def) return NULL;
    size_t idx = gb_runtime_find_property_index(instance->def, service_iid, property_iid);
    if (idx == SIZE_MAX || idx >= instance->value_count) return NULL;
    return instance->values[idx];
}

bool gb_runtime_set_property_value(gb_runtime_store *instance,
                                 uint8_t service_iid, uint8_t property_iid,
                                 const gb_value *value, bool require_writable)
{
    if (!instance || !instance->def || !value) return false;
    const gb_runtime_property *def = gb_runtime_find_property(instance->def, service_iid, property_iid);
    if (!def) return false;
    if (require_writable && !(def->access & (GB_ACCESS_WRITE | GB_ACCESS_ARGUMENT))) return false;
    if (!gb_runtime_validate_property_value(def, value)) return false;
    size_t idx = gb_runtime_find_property_index(instance->def, service_iid, property_iid);
    if (idx == SIZE_MAX || idx >= instance->value_count) return false;
    gb_value *copy = gb_value_clone(value);
    if (!copy) return false;
    gb_value_free(instance->values[idx]);
    instance->values[idx] = copy;
    return true;
}

int gb_runtime_scale_decimals(const gb_runtime_property *def)
{
    if (!def || def->scale <= 0.0) return 0;
    double decimals = -log10(def->scale);
    int rounded = (int)(decimals + 0.5);
    return rounded > 0 ? rounded : 0;
}

size_t gb_runtime_declared_wire_length(const gb_runtime_property *def)
{
    return def ? gb_format_wire_length(def->format) : 0;
}

uint16_t gb_runtime_decode_wire_strict(const gb_runtime_property *def,
                                     const uint8_t *data, size_t len,
                                     gb_value **out)
{
    *out = NULL;
    if (!def || !data) return 2;
    size_t expected = gb_format_wire_length(def->format);
    if (expected != 0 && len != expected) return 2;
    if (def->format == GB_FORMAT_STRING) {
        if (!gb_utf8_valid(data, len)) return 2;
        if (def->max_length >= 0 && len > (size_t)def->max_length) return 2;
    }
    gb_value *value = NULL;
    if (!gb_value_decode_wire(data, len, def->format, &value)) return 2;
    if (!gb_runtime_validate_property_value(def, value)) {
        gb_value_free(value);
        return 10; /* valueOutOfRange */
    }
    *out = value;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Deterministic CBOR local model encoder                              */
/* ------------------------------------------------------------------ */
static const gb_runtime_property *const *sorted_properties(const gb_runtime_service *s, size_t *out_count);
static const gb_runtime_action *const *sorted_actions(const gb_runtime_service *s, size_t *out_count);
static const gb_runtime_event *const *sorted_events(const gb_runtime_service *s, size_t *out_count);

static gb_value *encode_property(const gb_runtime_property *p)
{
    char name[128], safe[128];
    gb_naming_name(p->type_urn, name, sizeof(name));
    gb_naming_safe_name(name, safe, sizeof(safe));
    uint16_t type_code = 0;
    if (!gb_naming_type_code(p->type_urn, &type_code)) type_code = p->iid;

    gb_value *map = gb_value_new_object();
    if (!map) return NULL;
    bool ok = gb_value_object_put(map, "12", gb_value_new_unsigned(p->iid)) &&
              gb_value_object_put(map, "13", gb_value_new_unsigned(type_code)) &&
              gb_value_object_put(map, "14", gb_value_new_string(safe)) &&
              gb_value_object_put(map, "15", gb_value_new_string(p->description_zh ? p->description_zh : "")) &&
              gb_value_object_put(map, "16", gb_value_new_string(gb_format_name(p->format)));
    if (!ok) { gb_value_free(map); return NULL; }

    gb_value *access = gb_value_new_array();
    if (!access) { gb_value_free(map); return NULL; }
    if (p->access & GB_ACCESS_READ) ok = ok && gb_value_array_push(access, gb_value_new_string("R"));
    if (p->access & GB_ACCESS_WRITE) ok = ok && gb_value_array_push(access, gb_value_new_string("W"));
    if (p->access & GB_ACCESS_NOTIFY) ok = ok && gb_value_array_push(access, gb_value_new_string("U"));
    if (p->access & GB_ACCESS_ARGUMENT) ok = ok && gb_value_array_push(access, gb_value_new_string("A"));
    if (!ok || !gb_value_object_put(map, "17", access)) { gb_value_free(map); return NULL; }

    if (p->value_list && p->value_list_count > 0) {
        bool is_bitmap = p->format == GB_FORMAT_BITMASK8 || p->format == GB_FORMAT_BITMASK16;
        gb_value *list = gb_value_new_array();
        if (!list) { gb_value_free(map); return NULL; }
        for (size_t i = 0; i < p->value_list_count; i++) {
            const gb_runtime_value_entry *e = &p->value_list[i];
            gb_value *item = gb_value_new_object();
            if (!item ||
                !gb_value_object_put(item, "2", gb_value_new_string(e->description_zh ? e->description_zh : ""))) {
                gb_value_free(item);
                gb_value_free(list);
                gb_value_free(map);
                return NULL;
            }
            if (is_bitmap) {
                unsigned long long bit = e->bit >= 0 ? (unsigned long long)e->bit : 0;
                if (e->bit < 0 && e->value) {
                    uint64_t v = 0;
                    if (gb_value_as_u64(e->value, &v)) bit = (unsigned long long)v;
                }
                if (!gb_value_object_put(item, "38", gb_value_new_unsigned(bit)) ||
                    !gb_value_array_push(list, item)) {
                    gb_value_free(list);
                    gb_value_free(map);
                    return NULL;
                }
            } else {
                gb_value *effective = NULL;
                if (e->value) effective = gb_value_clone(e->value);
                else if (e->bit >= 0) effective = gb_value_new_unsigned((uint64_t)e->bit);
                if (effective && !gb_value_object_put(item, "19", effective)) {
                    gb_value_free(effective);
                    gb_value_free(item);
                    gb_value_free(list);
                    gb_value_free(map);
                    return NULL;
                }
                if (!gb_value_array_push(list, item)) {
                    gb_value_free(list);
                    gb_value_free(map);
                    return NULL;
                }
            }
        }
        if (!gb_value_object_put(map, "18", list)) { gb_value_free(map); return NULL; }
    }

    if (p->value_range && p->value_range_count >= 2) {
        int64_t step = p->value_range_count >= 3 ? p->value_range[2] : 1;
        bool is_scaled = p->format == GB_FORMAT_SCALED16 || p->format == GB_FORMAT_SCALED32;
        gb_value *range = gb_value_new_object();
        if (!range ||
            !gb_value_object_put(range, "35", gb_value_new_signed(p->value_range[0])) ||
            !gb_value_object_put(range, "36", gb_value_new_signed(p->value_range[1])) ||
            !gb_value_object_put(range, "37", gb_value_new_signed(step))) {
            gb_value_free(range);
            gb_value_free(map);
            return NULL;
        }
        if (is_scaled) {
            int decimals = gb_runtime_scale_decimals(p);
            if (decimals < 0) decimals = 0;
            if (!gb_value_object_put(range, "0", gb_value_new_unsigned((uint64_t)decimals)) ||
                !gb_value_object_put(map, "41", range)) {
                gb_value_free(range);
                gb_value_free(map);
                return NULL;
            }
        } else {
            if (!gb_value_object_put(map, "20", range)) { gb_value_free(map); return NULL; }
        }
    }

    if (p->unit && p->unit[0]) {
        if (!gb_value_object_put(map, "32", gb_value_new_string(p->unit))) {
            gb_value_free(map);
            return NULL;
        }
    }
    if (p->max_length >= 0) {
        if (!gb_value_object_put(map, "21", gb_value_new_unsigned((uint64_t)p->max_length))) {
            gb_value_free(map);
            return NULL;
        }
    }
    return map;
}

static bool argument_array(const gb_runtime_service *service,
                           const gb_runtime_argument *args, size_t count,
                           gb_value *target)
{
    for (size_t i = 0; i < count; i++) {
        const gb_runtime_property *p = gb_runtime_argument_property(service, &args[i]);
        if (!p) continue;
        gb_value *item = gb_value_new_object();
        if (!item || !gb_value_object_put(item, "12", gb_value_new_unsigned(p->iid)) ||
            !gb_value_array_push(target, item)) {
            gb_value_free(item);
            return false;
        }
    }
    return true;
}

static gb_value *encode_action(const gb_runtime_action *a, const gb_runtime_service *service)
{
    char name[128], camel[128];
    gb_naming_name(a->type_urn, name, sizeof(name));
    gb_naming_camel_case(name, camel, sizeof(camel));
    uint16_t type_code = 0;
    if (!gb_naming_type_code(a->type_urn, &type_code)) type_code = a->iid;
    gb_value *map = gb_value_new_object();
    if (!map) return NULL;
    gb_value *in = gb_value_new_array();
    gb_value *out = gb_value_new_array();
    if (!in || !out ||
        !gb_value_object_put(map, "21", gb_value_new_unsigned(a->iid)) ||
        !gb_value_object_put(map, "22", gb_value_new_unsigned(type_code)) ||
        !gb_value_object_put(map, "23", gb_value_new_string(camel)) ||
        !gb_value_object_put(map, "24", gb_value_new_string(a->description_zh ? a->description_zh : "")) ||
        !argument_array(service, a->input, a->input_count, in) ||
        !gb_value_object_put(map, "25", in)) {
        if (!in || !gb_value_object_get(map, "25")) gb_value_free(in);
        gb_value_free(out);
        gb_value_free(map);
        return NULL;
    }
    if (a->output_count > 0) {
        if (!argument_array(service, a->output, a->output_count, out) ||
            !gb_value_object_put(map, "26", out)) {
            if (!gb_value_object_get(map, "26")) gb_value_free(out);
            gb_value_free(map);
            return NULL;
        }
    } else {
        gb_value_free(out);
    }
    return map;
}

static gb_value *encode_event(const gb_runtime_event *e, const gb_runtime_service *service)
{
    char name[128], camel[128];
    gb_naming_name(e->type_urn, name, sizeof(name));
    gb_naming_camel_case(name, camel, sizeof(camel));
    uint16_t type_code = 0;
    if (!gb_naming_type_code(e->type_urn, &type_code)) type_code = e->iid;
    gb_value *map = gb_value_new_object();
    if (!map) return NULL;
    gb_value *args = gb_value_new_array();
    if (!args ||
        !gb_value_object_put(map, "27", gb_value_new_unsigned(e->iid)) ||
        !gb_value_object_put(map, "28", gb_value_new_unsigned(type_code)) ||
        !gb_value_object_put(map, "29", gb_value_new_string(camel)) ||
        !gb_value_object_put(map, "30", gb_value_new_string(e->description_zh ? e->description_zh : "")) ||
        !argument_array(service, e->arguments, e->argument_count, args) ||
        !gb_value_object_put(map, "31", args)) {
        if (!args || !gb_value_object_get(map, "31")) gb_value_free(args);
        gb_value_free(map);
        return NULL;
    }
    return map;
}

static const gb_runtime_service *const *sorted_services(const gb_runtime_model *def, size_t *out_count);
static const gb_runtime_service *const *sorted_services(const gb_runtime_model *def, size_t *out_count)
{
    size_t n = def->service_count;
    const gb_runtime_service **arr = n ? (const gb_runtime_service **)calloc(n, sizeof(*arr)) : NULL;
    if (n && !arr) return NULL;
    for (size_t i = 0; i < n; i++) arr[i] = &def->services[i];
    for (size_t i = 1; i < n; i++) {
        const gb_runtime_service *key = arr[i];
        size_t j = i;
        while (j > 0 && arr[j - 1]->iid > key->iid) { arr[j] = arr[j - 1]; j--; }
        arr[j] = key;
    }
    *out_count = n;
    return arr;
}

static const gb_runtime_property *const *sorted_properties(const gb_runtime_service *s, size_t *out_count)
{
    size_t n = s->property_count;
    const gb_runtime_property **arr = n ? (const gb_runtime_property **)calloc(n, sizeof(*arr)) : NULL;
    if (n && !arr) return NULL;
    for (size_t i = 0; i < n; i++) arr[i] = &s->properties[i];
    for (size_t i = 1; i < n; i++) {
        const gb_runtime_property *key = arr[i];
        size_t j = i;
        while (j > 0 && arr[j - 1]->iid > key->iid) { arr[j] = arr[j - 1]; j--; }
        arr[j] = key;
    }
    *out_count = n;
    return arr;
}

static const gb_runtime_action *const *sorted_actions(const gb_runtime_service *s, size_t *out_count)
{
    size_t n = s->action_count;
    const gb_runtime_action **arr = n ? (const gb_runtime_action **)calloc(n, sizeof(*arr)) : NULL;
    if (n && !arr) return NULL;
    for (size_t i = 0; i < n; i++) arr[i] = &s->actions[i];
    for (size_t i = 1; i < n; i++) {
        const gb_runtime_action *key = arr[i];
        size_t j = i;
        while (j > 0 && arr[j - 1]->iid > key->iid) { arr[j] = arr[j - 1]; j--; }
        arr[j] = key;
    }
    *out_count = n;
    return arr;
}

static const gb_runtime_event *const *sorted_events(const gb_runtime_service *s, size_t *out_count)
{
    size_t n = s->event_count;
    const gb_runtime_event **arr = n ? (const gb_runtime_event **)calloc(n, sizeof(*arr)) : NULL;
    if (n && !arr) return NULL;
    for (size_t i = 0; i < n; i++) arr[i] = &s->events[i];
    for (size_t i = 1; i < n; i++) {
        const gb_runtime_event *key = arr[i];
        size_t j = i;
        while (j > 0 && arr[j - 1]->iid > key->iid) { arr[j] = arr[j - 1]; j--; }
        arr[j] = key;
    }
    *out_count = n;
    return arr;
}

static gb_value *encode_service(const gb_runtime_service *s)
{
    char name[128], upper[128];
    gb_naming_name(s->type_urn, name, sizeof(name));
    gb_naming_upper_camel_case(name, upper, sizeof(upper));
    uint16_t type_code = 0;
    if (!gb_naming_type_code(s->type_urn, &type_code)) type_code = s->iid;

    gb_value *map = gb_value_new_object();
    if (!map) return NULL;
    if (!gb_value_object_put(map, "5", gb_value_new_unsigned(s->iid)) ||
        !gb_value_object_put(map, "6", gb_value_new_unsigned(type_code)) ||
        !gb_value_object_put(map, "7", gb_value_new_string(upper)) ||
        !gb_value_object_put(map, "8", gb_value_new_string(s->description_zh ? s->description_zh : ""))) {
        gb_value_free(map);
        return NULL;
    }
    size_t count = 0;
    const gb_runtime_property *const *props = sorted_properties(s, &count);
    gb_value *plist = gb_value_new_array();
    if (!plist) { free_const(props); gb_value_free(map); return NULL; }
    bool ok = true;
    for (size_t i = 0; i < count && ok; i++) {
        gb_value *ep = encode_property(props[i]);
        ok = ep && gb_value_array_push(plist, ep);
        if (!ok) gb_value_free(ep);
    }
    free_const(props);
    if (!ok || !gb_value_object_put(map, "9", plist)) { gb_value_free(plist); gb_value_free(map); return NULL; }

    if (s->action_count > 0) {
        const gb_runtime_action *const *acts = sorted_actions(s, &count);
        gb_value *alist = gb_value_new_array();
        if (!alist) { free_const(acts); gb_value_free(map); return NULL; }
        for (size_t i = 0; i < count && ok; i++) {
            gb_value *ea = encode_action(acts[i], s);
            ok = ea && gb_value_array_push(alist, ea);
            if (!ok) gb_value_free(ea);
        }
        free_const(acts);
        if (!ok || !gb_value_object_put(map, "10", alist)) { gb_value_free(alist); gb_value_free(map); return NULL; }
    }
    if (s->event_count > 0) {
        const gb_runtime_event *const *evs = sorted_events(s, &count);
        gb_value *elist = gb_value_new_array();
        if (!elist) { free_const(evs); gb_value_free(map); return NULL; }
        for (size_t i = 0; i < count && ok; i++) {
            gb_value *ee = encode_event(evs[i], s);
            ok = ee && gb_value_array_push(elist, ee);
            if (!ok) gb_value_free(ee);
        }
        free_const(evs);
        if (!ok || !gb_value_object_put(map, "11", elist)) { gb_value_free(elist); gb_value_free(map); return NULL; }
    }
    return map;
}

bool gb_runtime_encode_cbor(const gb_runtime_model *def,
                          const uint8_t *model_id, size_t model_id_len,
                          gb_buf *out)
{
    if (!def || !model_id || !out) return false;
    gb_value *root = gb_value_new_object();
    if (!root) return false;
    if (!gb_value_object_put(root, "1", gb_value_new_bytes(model_id, model_id_len))) {
        gb_value_free(root);
        return false;
    }
    if (def->description_zh && def->description_zh[0]) {
        if (!gb_value_object_put(root, "2", gb_value_new_string(def->description_zh))) {
            gb_value_free(root);
            return false;
        }
    }
    size_t count = 0;
    const gb_runtime_service *const *services = sorted_services(def, &count);
    gb_value *slist = gb_value_new_array();
    if (!slist) { free_const(services); gb_value_free(root); return false; }
    bool ok = true;
    for (size_t i = 0; i < count && ok; i++) {
        gb_value *es = encode_service(services[i]);
        ok = es && gb_value_array_push(slist, es);
        if (!ok) gb_value_free(es);
    }
    free_const(services);
    if (!ok || !gb_value_object_put(root, "4", slist)) {
        gb_value_free(slist);
        gb_value_free(root);
        return false;
    }
    ok = gb_cbor_encode(root, out);
    gb_value_free(root);
    return ok;
}

/* ------------------------------------------------------------------ */
/* Flatten a generated GbProduct tree into runtime descriptors         */
/* ------------------------------------------------------------------ */
static void *rt_alloc(gb_runtime_model *model, size_t size)
{
    void *p = calloc(1, size ? size : 1);
    if (!p) return NULL;
    if (model->owned_count == model->owned_cap) {
        size_t cap = model->owned_cap ? model->owned_cap * 2 : 16;
        void **grown = (void **)realloc(model->owned, cap * sizeof(*grown));
        if (!grown) { free(p); return NULL; }
        model->owned = grown;
        model->owned_cap = cap;
    }
    model->owned[model->owned_count++] = p;
    return p;
}

static bool rt_track_value(gb_runtime_model *model, gb_value *value)
{
    if (!value) return false;
    if (model->owned_value_count == model->owned_value_cap) {
        size_t cap = model->owned_value_cap ? model->owned_value_cap * 2 : 8;
        gb_value **grown = (gb_value **)realloc(model->owned_values, cap * sizeof(*grown));
        if (!grown) return false;
        model->owned_values = grown;
        model->owned_value_cap = cap;
    }
    model->owned_values[model->owned_value_count++] = value;
    return true;
}

static char *rt_strdup(gb_runtime_model *model, const char *text)
{
    if (!text) return NULL;
    size_t len = strlen(text) + 1;
    char *copy = (char *)rt_alloc(model, len);
    if (copy) memcpy(copy, text, len);
    return copy;
}

static gb_format map_model_format(GbFormat format)
{
    switch (format) {
    case GB_MODEL_FORMAT_BOOL: return GB_FORMAT_BOOL;
    case GB_MODEL_FORMAT_STRING: return GB_FORMAT_STRING;
    case GB_MODEL_FORMAT_UINT8: return GB_FORMAT_UINT8;
    case GB_MODEL_FORMAT_UINT16: return GB_FORMAT_UINT16;
    case GB_MODEL_FORMAT_UINT32: return GB_FORMAT_UINT32;
    case GB_MODEL_FORMAT_INT8: return GB_FORMAT_INT8;
    case GB_MODEL_FORMAT_INT16: return GB_FORMAT_INT16;
    case GB_MODEL_FORMAT_INT32: return GB_FORMAT_INT32;
    case GB_MODEL_FORMAT_INT64: return GB_FORMAT_INT32;
    case GB_MODEL_FORMAT_INT: return GB_FORMAT_INT32;
    case GB_MODEL_FORMAT_SCALED16: return GB_FORMAT_SCALED16;
    case GB_MODEL_FORMAT_SCALED32: return GB_FORMAT_SCALED32;
    case GB_MODEL_FORMAT_BITMASK8: return GB_FORMAT_BITMASK8;
    case GB_MODEL_FORMAT_BITMASK16: return GB_FORMAT_BITMASK16;
    case GB_MODEL_FORMAT_BITMAP8: return GB_FORMAT_UINT8;
    case GB_MODEL_FORMAT_BITMAP16: return GB_FORMAT_UINT16;
    case GB_MODEL_FORMAT_BITMAP32: return GB_FORMAT_UINT32;
    case GB_MODEL_FORMAT_HEX:
    case GB_MODEL_FORMAT_TLV8: return GB_FORMAT_UINT8_ARRAY;
    case GB_MODEL_FORMAT_FLOAT: return GB_FORMAT_SCALED32;
    default: return GB_FORMAT_UINT8;
    }
}

static bool model_format_signed(GbFormat format)
{
    switch (format) {
    case GB_MODEL_FORMAT_INT8:
    case GB_MODEL_FORMAT_INT16:
    case GB_MODEL_FORMAT_INT32:
    case GB_MODEL_FORMAT_INT64:
    case GB_MODEL_FORMAT_INT:
    case GB_MODEL_FORMAT_SCALED16:
    case GB_MODEL_FORMAT_SCALED32:
        return true;
    default:
        return false;
    }
}

static gb_value *runtime_json_scalar(GbFormat model_format, const GbJsonValue *v)
{
    if (!v) return NULL;
    switch (v->type) {
    case GB_JSON_BOOLEAN:
        return v->data.boolean ? gb_value_new_bool(v->data.boolean->value) : NULL;
    case GB_JSON_STRING:
        if (!v->data.string) return NULL;
        return gb_value_new_string_len((const uint8_t *)v->data.string->value,
                                       v->data.string->length);
    case GB_JSON_NUMBER:
        if (!v->data.number) return NULL;
        if (v->data.number->type == GB_JSON_NUMBER_FLOAT) {
            return gb_value_new_double(v->data.number->value.floatValue);
        }
        if (model_format_signed(model_format) || v->data.number->value.intValue < 0) {
            return gb_value_new_signed((int64_t)v->data.number->value.intValue);
        }
        return gb_value_new_unsigned((uint64_t)(uint32_t)v->data.number->value.intValue);
    default:
        return NULL;
    }
}

static bool json_number_i64(const GbJsonValue *v, int64_t *out)
{
    if (!v || v->type != GB_JSON_NUMBER || !v->data.number) return false;
    if (v->data.number->type == GB_JSON_NUMBER_INTEGER) {
        *out = (int64_t)v->data.number->value.intValue;
    } else {
        *out = (int64_t)v->data.number->value.floatValue;
    }
    return true;
}

static const char *copy_urn(gb_runtime_model *rm, const char *raw,
                            const GbUrn *urn, GbUrnType type)
{
    if (raw && raw[0]) return rt_strdup(rm, raw);
    if (urn && urn->ns && urn->name) {
        char buffer[320];
        const char *type_name = GbUrnType_ToString(type);
        if (!type_name) type_name = "unknown";
        if (urn->vendor && urn->vendor[0]) {
            snprintf(buffer, sizeof(buffer), "urn:%s:%s:%s:%08x:%s",
                     urn->ns, type_name, urn->name, urn->value, urn->vendor);
        } else {
            snprintf(buffer, sizeof(buffer), "urn:%s:%s:%s:%08x",
                     urn->ns, type_name, urn->name, urn->value);
        }
        return rt_strdup(rm, buffer);
    }
    return rt_strdup(rm, "");
}

static const gb_runtime_property *property_by_iid(const gb_runtime_service *service,
                                                  uint16_t iid)
{
    if (!service) return NULL;
    for (size_t i = 0; i < service->property_count; i++) {
        if (service->properties[i].iid == (uint8_t)iid) return &service->properties[i];
    }
    return NULL;
}

const gb_runtime_property *gb_runtime_argument_property(const gb_runtime_service *service,
                                                        const gb_runtime_argument *argument)
{
    if (!service || !argument) return NULL;
    if (argument->has_property_iid) {
        const gb_runtime_property *p = property_by_iid(service, argument->property_iid);
        if (p) return p;
    }
    return gb_runtime_service_property_for_urn(service, argument->type_urn);
}

static gb_runtime_argument *build_arguments(gb_runtime_model *rm,
                                            const gb_runtime_service *service,
                                            const GbList *list,
                                            size_t *out_count)
{
    size_t count = GbList_GetSize(list);
    *out_count = 0;
    if (count == 0) return NULL;
    gb_runtime_argument *args = (gb_runtime_argument *)rt_alloc(
        rm, count * sizeof(*args));
    if (!args) return NULL;
    for (size_t i = 0; i < count; i++) {
        const GbArgument *arg = (const GbArgument *)GbList_GetAt(list, (uint32_t)i);
        if (!arg) continue;
        const gb_runtime_property *prop = property_by_iid(service, arg->iid);
        args[i].property_iid = (uint8_t)arg->iid;
        args[i].has_property_iid = prop != NULL;
        args[i].type_urn = prop ? prop->type_urn : "";
        *out_count = i + 1;
    }
    return args;
}

bool gb_runtime_model_build(const GbProduct *product, gb_runtime_model *out)
{
    if (!product || !out) return false;
    memset(out, 0, sizeof(*out));

    out->type_urn = rt_strdup(out, product->type_urn ? product->type_urn : "");
    out->description_zh = rt_strdup(out, product->description ? product->description : "");
    if (!out->type_urn || !out->description_zh) {
        gb_runtime_model_free(out);
        return false;
    }

    size_t service_count = GbList_GetSize(&product->device.services);
    out->service_count = service_count;
    if (service_count == 0) return true;
    gb_runtime_service *services = (gb_runtime_service *)rt_alloc(
        out, service_count * sizeof(*services));
    if (!services) { gb_runtime_model_free(out); return false; }

    for (size_t si = 0; si < service_count; si++) {
        const GbService *service = (const GbService *)GbList_GetAt(
            &product->device.services, (uint32_t)si);
        if (!service) continue;
        gb_runtime_service *rs = &services[si];
        rs->iid = (uint8_t)service->iid;
        rs->type_urn = copy_urn(out, service->type_urn, &service->type,
                                GB_MODEL_URN_SERVICE);
        rs->description_zh = rt_strdup(out, service->description ? service->description : "");
        if (!rs->type_urn || !rs->description_zh) {
            gb_runtime_model_free(out);
            return false;
        }

        size_t property_count = GbList_GetSize(&service->properties);
        rs->property_count = property_count;
        gb_runtime_property *properties = NULL;
        if (property_count > 0) {
            properties = (gb_runtime_property *)rt_alloc(
                out, property_count * sizeof(*properties));
            if (!properties) { gb_runtime_model_free(out); return false; }
            for (size_t pi = 0; pi < property_count; pi++) {
                const GbProperty *property = (const GbProperty *)GbList_GetAt(
                    &service->properties, (uint32_t)pi);
                if (!property) continue;
                gb_runtime_property *rp = &properties[pi];
                rp->iid = (uint8_t)property->iid;
                rp->service_iid = rs->iid;
                rp->type_urn = copy_urn(out, property->type_urn, &property->type,
                                        GB_MODEL_URN_PROPERTY);
                rp->description_zh = rt_strdup(out, property->description ? property->description : "");
                rp->access = (uint8_t)property->access;
                rp->format = map_model_format(property->format);
                rp->unit = property->unit ? rt_strdup(out, property->unit) : NULL;
                rp->scale = property->scale;
                rp->max_length = property->maxLength > 0 ? (int32_t)property->maxLength : -1;
                if (!rp->type_urn || !rp->description_zh) {
                    gb_runtime_model_free(out);
                    return false;
                }

                if (property->valueList) {
                    size_t entry_count = GbValueList_GetSize(property->valueList);
                    rp->value_list_count = entry_count;
                    if (entry_count > 0) {
                        gb_runtime_value_entry *entries = (gb_runtime_value_entry *)rt_alloc(
                            out, entry_count * sizeof(*entries));
                        if (!entries) { gb_runtime_model_free(out); return false; }
                        for (size_t ei = 0; ei < entry_count; ei++) {
                            const GbValueListEntry *entry = GbValueList_GetAt(
                                property->valueList, (uint32_t)ei);
                            if (!entry) continue;
                            entries[ei].description_zh = entry->description
                                ? rt_strdup(out, entry->description) : NULL;
                            entries[ei].bit = (entry->isBit || rp->format == GB_FORMAT_BITMASK8 ||
                                               rp->format == GB_FORMAT_BITMASK16)
                                ? (int)entry->bit : -1;
                            if (entry->value) {
                                gb_value *v = runtime_json_scalar(property->format, entry->value);
                                if (v) {
                                    if (!rt_track_value(out, v)) {
                                        gb_value_free(v);
                                        gb_runtime_model_free(out);
                                        return false;
                                    }
                                    entries[ei].value = v;
                                }
                            }
                        }
                        rp->value_list = entries;
                    }
                }

                if (property->valueRange && property->valueRange->min &&
                    property->valueRange->max) {
                    int64_t min = 0, max = 0, step = 1;
                    bool have_min = json_number_i64(property->valueRange->min, &min);
                    bool have_max = json_number_i64(property->valueRange->max, &max);
                    bool have_step = property->valueRange->step
                        ? json_number_i64(property->valueRange->step, &step) : false;
                    if (have_min && have_max) {
                        int64_t *range = (int64_t *)rt_alloc(out, 3 * sizeof(*range));
                        if (!range) { gb_runtime_model_free(out); return false; }
                        range[0] = min;
                        range[1] = max;
                        range[2] = have_step ? step : 1;
                        rp->value_range = range;
                        rp->value_range_count = 3;
                    }
                }
            }
            rs->properties = properties;
        }

        size_t action_count = GbList_GetSize(&service->actions);
        rs->action_count = action_count;
        if (action_count > 0) {
            gb_runtime_action *actions = (gb_runtime_action *)rt_alloc(
                out, action_count * sizeof(*actions));
            if (!actions) { gb_runtime_model_free(out); return false; }
            for (size_t ai = 0; ai < action_count; ai++) {
                const GbAction *action = (const GbAction *)GbList_GetAt(
                    &service->actions, (uint32_t)ai);
                if (!action) continue;
                gb_runtime_action *ra = &actions[ai];
                ra->iid = (uint8_t)action->iid;
                ra->service_iid = rs->iid;
                ra->type_urn = copy_urn(out, action->type_urn, &action->type,
                                        GB_MODEL_URN_ACTION);
                ra->description_zh = rt_strdup(out, action->description ? action->description : "");
                if (!ra->type_urn || !ra->description_zh) {
                    gb_runtime_model_free(out);
                    return false;
                }
                ra->input = build_arguments(out, rs, &action->in, &ra->input_count);
                ra->output = build_arguments(out, rs, &action->out, &ra->output_count);
            }
            rs->actions = actions;
        }

        size_t event_count = GbList_GetSize(&service->events);
        rs->event_count = event_count;
        if (event_count > 0) {
            gb_runtime_event *events = (gb_runtime_event *)rt_alloc(
                out, event_count * sizeof(*events));
            if (!events) { gb_runtime_model_free(out); return false; }
            for (size_t ei = 0; ei < event_count; ei++) {
                const GbEvent *event = (const GbEvent *)GbList_GetAt(
                    &service->events, (uint32_t)ei);
                if (!event) continue;
                gb_runtime_event *re = &events[ei];
                re->iid = (uint8_t)event->iid;
                re->service_iid = rs->iid;
                re->type_urn = copy_urn(out, event->type_urn, &event->type,
                                        GB_MODEL_URN_EVENT);
                re->description_zh = rt_strdup(out, event->description ? event->description : "");
                if (!re->type_urn || !re->description_zh) {
                    gb_runtime_model_free(out);
                    return false;
                }
                re->arguments = build_arguments(out, rs, &event->arguments,
                                                &re->argument_count);
            }
            rs->events = events;
        }
    }
    out->services = services;
    return true;
}

void gb_runtime_model_free(gb_runtime_model *model)
{
    if (!model) return;
    for (size_t i = 0; i < model->owned_value_count; i++) {
        gb_value_free(model->owned_values[i]);
    }
    free(model->owned_values);
    model->owned_values = NULL;
    model->owned_value_count = 0;
    model->owned_value_cap = 0;
    for (size_t i = 0; i < model->owned_count; i++) {
        free(model->owned[i]);
    }
    free(model->owned);
    model->owned = NULL;
    model->owned_count = 0;
    model->owned_cap = 0;
    model->services = NULL;
    model->service_count = 0;
    model->type_urn = NULL;
    model->description_zh = NULL;
}
