#include "gb_crypto_internal.h"

#include "gbcore/stack/platform/gb_platform.h"

#include <string.h>

typedef struct gb_mod {
    gb_fe modulus;
    uint32_t n0inv;
    gb_fe r2;
} gb_mod;

static const gb_mod gb_mod_p = {
    { { 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0x00000000U,
        0x00000000U, 0x00000000U, 0x00000001U, 0xFFFFFFFFU } },
    0x00000001U,
    { { 0x00000003U, 0x00000000U, 0xFFFFFFFFU, 0xFFFFFFFBU,
        0xFFFFFFFEU, 0xFFFFFFFFU, 0xFFFFFFFDU, 0x00000004U } }
};

static const gb_mod gb_mod_n = {
    { { 0xFC632551U, 0xF3B9CAC2U, 0xA7179E84U, 0xBCE6FAADU,
        0xFFFFFFFFU, 0xFFFFFFFFU, 0x00000000U, 0xFFFFFFFFU } },
    0xEE00BC4FU,
    { { 0xBE79EEA2U, 0x83244C95U, 0x49BD6FA6U, 0x4699799CU,
        0x2B6BEC59U, 0x2845B239U, 0xF3D95620U, 0x66E12D94U } }
};

static const gb_fe gb_fe_b = {
    { 0x27D2604BU, 0x3BCE3C3EU, 0xCC53B0F6U, 0x651D06B0U,
      0x769886BCU, 0xB3EBBD55U, 0xAA3A93E7U, 0x5AC635D8U }
};

static const gb_fe gb_fe_sqrt_exp = {
    { 0x00000000U, 0x00000000U, 0x40000000U, 0x00000000U,
      0x00000000U, 0x40000000U, 0xC0000000U, 0x3FFFFFFFU }
};

const gb_p256_point gb_p256_generator_point = {
    { 0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47,
      0xF8, 0xBC, 0xE6, 0xE5, 0x63, 0xA4, 0x40, 0xF2,
      0x77, 0x03, 0x7D, 0x81, 0x2D, 0xEB, 0x33, 0xA0,
      0xF4, 0xA1, 0x39, 0x45, 0xD8, 0x98, 0xC2, 0x96 },
    { 0x4F, 0xE3, 0x42, 0xE2, 0xFE, 0x1A, 0x7F, 0x9B,
      0x8E, 0xE7, 0xEB, 0x4A, 0x7C, 0x0F, 0x9E, 0x16,
      0x2B, 0xCE, 0x33, 0x57, 0x6B, 0x31, 0x5E, 0xCE,
      0xCB, 0xB6, 0x40, 0x68, 0x37, 0xBF, 0x51, 0xF5 },
    false
};

const gb_p256_point gb_p256_spake_m_point = {
    { 0x88, 0x6E, 0x2F, 0x97, 0xAC, 0xE4, 0x6E, 0x55,
      0xBA, 0x9D, 0xD7, 0x24, 0x25, 0x79, 0xF2, 0x99,
      0x3B, 0x64, 0xE1, 0x6E, 0xF3, 0xDC, 0xAB, 0x95,
      0xAF, 0xD4, 0x97, 0x33, 0x3D, 0x8F, 0xA1, 0x2F },
    { 0x5F, 0xF3, 0x55, 0x16, 0x3E, 0x43, 0xCE, 0x22,
      0x4E, 0x0B, 0x0E, 0x65, 0xFF, 0x02, 0xAC, 0x8E,
      0x5C, 0x7B, 0xE0, 0x94, 0x19, 0xC7, 0x85, 0xE0,
      0xCA, 0x54, 0x7D, 0x55, 0xA1, 0x2E, 0x2D, 0x20 },
    false
};

const gb_p256_point gb_p256_spake_n_point = {
    { 0xD8, 0xBB, 0xD6, 0xC6, 0x39, 0xC6, 0x29, 0x37,
      0xB0, 0x4D, 0x99, 0x7F, 0x38, 0xC3, 0x77, 0x07,
      0x19, 0xC6, 0x29, 0xD7, 0x01, 0x4D, 0x49, 0xA2,
      0x4B, 0x4F, 0x98, 0xBA, 0xA1, 0x29, 0x2B, 0x49 },
    { 0x07, 0xD6, 0x0A, 0xA6, 0xBF, 0xAD, 0xE4, 0x50,
      0x08, 0xA6, 0x36, 0x33, 0x7F, 0x51, 0x68, 0xC6,
      0x4D, 0x9B, 0xD3, 0x60, 0x34, 0x80, 0x8C, 0xD5,
      0x64, 0x49, 0x0B, 0x1E, 0x65, 0x6E, 0xDB, 0xE7 },
    false
};

/* ------------------------------------------------------------------------- */
/* Field element helpers                                                      */
/* ------------------------------------------------------------------------- */

static void fe_from_u32(uint32_t value, gb_fe *out)
{
    memset(out, 0, sizeof(*out));
    out->w[0] = value;
}

static int fe_cmp(const gb_fe *a, const gb_fe *b)
{
    size_t i = 8;
    while (i > 0) {
        i--;
        if (a->w[i] < b->w[i]) {
            return -1;
        }
        if (a->w[i] > b->w[i]) {
            return 1;
        }
    }
    return 0;
}

static uint32_t fe_add_raw(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    uint64_t carry = 0;
    size_t i;
    for (i = 0; i < 8; i++) {
        uint64_t sum = (uint64_t)a->w[i] + (uint64_t)b->w[i] + carry;
        out->w[i] = (uint32_t)sum;
        carry = sum >> 32;
    }
    return (uint32_t)carry;
}

static uint32_t fe_sub_raw(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    uint64_t borrow = 0;
    size_t i;
    for (i = 0; i < 8; i++) {
        uint64_t ai = (uint64_t)a->w[i];
        uint64_t bi = (uint64_t)b->w[i] + borrow;
        uint64_t diff = ai - bi;
        out->w[i] = (uint32_t)diff;
        borrow = ai < bi ? 1U : 0U;
    }
    return (uint32_t)borrow;
}

static void fe_add_mod(const gb_mod *m, const gb_fe *a, const gb_fe *b,
                       gb_fe *out)
{
    gb_fe sum;
    uint32_t carry = fe_add_raw(a, b, &sum);
    if (carry != 0 || fe_cmp(&sum, &m->modulus) >= 0) {
        gb_fe reduced;
        fe_sub_raw(&sum, &m->modulus, &reduced);
        *out = reduced;
    } else {
        *out = sum;
    }
}

static void fe_sub_mod(const gb_mod *m, const gb_fe *a, const gb_fe *b,
                       gb_fe *out)
{
    gb_fe diff;
    uint32_t borrow = fe_sub_raw(a, b, &diff);
    if (borrow != 0) {
        gb_fe fixed;
        fe_add_raw(&diff, &m->modulus, &fixed);
        *out = fixed;
    } else {
        *out = diff;
    }
}

static void fe_neg_mod(const gb_mod *m, const gb_fe *a, gb_fe *out)
{
    if (gb_p256_fe_is_zero(a)) {
        *out = *a;
    } else {
        gb_fe neg;
        fe_sub_raw(&m->modulus, a, &neg);
        *out = neg;
    }
}

static void mod_reduce_once(const gb_mod *m, const gb_fe *a, gb_fe *out)
{
    if (fe_cmp(a, &m->modulus) >= 0) {
        gb_fe reduced;
        fe_sub_raw(a, &m->modulus, &reduced);
        *out = reduced;
    } else {
        *out = *a;
    }
}

/* a * b * R^-1 mod m, with R = 2^256 (32-bit limb Montgomery reduction). */
static void montgomery_mul(const gb_mod *m, const gb_fe *a, const gb_fe *b,
                           gb_fe *out)
{
    uint32_t t[18];
    gb_fe result;
    size_t i, j;

    memset(t, 0, sizeof(t));

    for (i = 0; i < 8; i++) {
        uint64_t carry = 0;
        uint64_t bi = (uint64_t)b->w[i];
        for (j = 0; j < 8; j++) {
            uint64_t sum = bi * (uint64_t)a->w[j] +
                           (uint64_t)t[i + j] + carry;
            t[i + j] = (uint32_t)sum;
            carry = sum >> 32;
        }
        t[i + 8] = (uint32_t)((uint64_t)t[i + 8] + carry);
    }

    for (i = 0; i < 8; i++) {
        uint64_t q = ((uint64_t)t[i] * (uint64_t)m->n0inv) & 0xFFFFFFFFULL;
        uint64_t carry = 0;
        size_t index;
        uint64_t extra;
        for (j = 0; j < 8; j++) {
            uint64_t sum = q * (uint64_t)m->modulus.w[j] +
                           (uint64_t)t[i + j] + carry;
            t[i + j] = (uint32_t)sum;
            carry = sum >> 32;
        }
        index = i + 8;
        extra = carry;
        while (extra != 0 && index < 18) {
            uint64_t sum = (uint64_t)t[index] + extra;
            t[index] = (uint32_t)sum;
            extra = sum >> 32;
            index++;
        }
    }

    for (i = 0; i < 8; i++) {
        result.w[i] = t[i + 8];
    }
    if (t[16] != 0 || fe_cmp(&result, &m->modulus) >= 0) {
        gb_fe reduced;
        fe_sub_raw(&result, &m->modulus, &reduced);
        result = reduced;
    }
    *out = result;
}

static void fe_mul_mod(const gb_mod *m, const gb_fe *a, const gb_fe *b,
                       gb_fe *out)
{
    gb_fe ar, br, am;
    mod_reduce_once(m, a, &ar);
    mod_reduce_once(m, b, &br);
    montgomery_mul(m, &ar, &m->r2, &am);
    montgomery_mul(m, &am, &br, out);
}

static void fe_sqr_mod(const gb_mod *m, const gb_fe *a, gb_fe *out)
{
    fe_mul_mod(m, a, a, out);
}

static bool fe_bit(const gb_fe *a, size_t bit)
{
    return ((a->w[bit / 32] >> (unsigned int)(bit % 32)) & 1U) != 0;
}

static void fe_power_mod(const gb_mod *m, const gb_fe *base,
                         const gb_fe *exponent, gb_fe *out)
{
    gb_fe one, one_reduced, result, base_reduced, base_mont, product;
    size_t i;

    fe_from_u32(1U, &one);
    mod_reduce_once(m, &one, &one_reduced);
    montgomery_mul(m, &one_reduced, &m->r2, &result);
    mod_reduce_once(m, base, &base_reduced);
    montgomery_mul(m, &base_reduced, &m->r2, &base_mont);

    for (i = 256; i > 0; i--) {
        size_t bit = i - 1;
        montgomery_mul(m, &result, &result, &product);
        result = product;
        if (fe_bit(exponent, bit)) {
            montgomery_mul(m, &result, &base_mont, &product);
            result = product;
        }
    }
    montgomery_mul(m, &result, &one, &product);
    *out = product;
}

static void fe_inverse_mod(const gb_mod *m, const gb_fe *a, gb_fe *out)
{
    gb_fe exponent = m->modulus;
    exponent.w[0] = (uint32_t)(exponent.w[0] - 2U);
    fe_power_mod(m, a, &exponent, out);
}

void gb_p256_fe_from_be(const uint8_t in[32], gb_fe *out)
{
    size_t i;
    for (i = 0; i < 8; i++) {
        size_t off = 28 - 4 * i;
        out->w[i] = ((uint32_t)in[off] << 24) |
                    ((uint32_t)in[off + 1] << 16) |
                    ((uint32_t)in[off + 2] << 8) |
                    (uint32_t)in[off + 3];
    }
}

void gb_p256_fe_to_be(const gb_fe *in, uint8_t out[32])
{
    size_t i;
    for (i = 0; i < 8; i++) {
        size_t off = 28 - 4 * i;
        uint32_t word = in->w[i];
        out[off] = (uint8_t)(word >> 24);
        out[off + 1] = (uint8_t)(word >> 16);
        out[off + 2] = (uint8_t)(word >> 8);
        out[off + 3] = (uint8_t)word;
    }
}

bool gb_p256_fe_is_zero(const gb_fe *a)
{
    uint32_t acc = 0;
    size_t i;
    for (i = 0; i < 8; i++) {
        acc = (uint32_t)(acc | a->w[i]);
    }
    return acc == 0;
}

bool gb_p256_fe_is_odd(const gb_fe *a)
{
    return (a->w[0] & 1U) != 0;
}

bool gb_p256_fe_equal(const gb_fe *a, const gb_fe *b)
{
    uint32_t diff = 0;
    size_t i;
    for (i = 0; i < 8; i++) {
        diff = (uint32_t)(diff | (a->w[i] ^ b->w[i]));
    }
    return diff == 0;
}

void gb_p256_fe_add(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    fe_add_mod(&gb_mod_p, a, b, out);
}

void gb_p256_fe_sub(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    fe_sub_mod(&gb_mod_p, a, b, out);
}

void gb_p256_fe_neg(const gb_fe *a, gb_fe *out)
{
    fe_neg_mod(&gb_mod_p, a, out);
}

void gb_p256_fe_mul(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    fe_mul_mod(&gb_mod_p, a, b, out);
}

void gb_p256_fe_sqr(const gb_fe *a, gb_fe *out)
{
    fe_sqr_mod(&gb_mod_p, a, out);
}

void gb_p256_fe_inv(const gb_fe *a, gb_fe *out)
{
    fe_inverse_mod(&gb_mod_p, a, out);
}

void gb_p256_order_reduce_once(const gb_fe *in, gb_fe *out)
{
    mod_reduce_once(&gb_mod_n, in, out);
}

void gb_p256_order_add_fn(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    fe_add_mod(&gb_mod_n, a, b, out);
}

void gb_p256_order_mul_fn(const gb_fe *a, const gb_fe *b, gb_fe *out)
{
    fe_mul_mod(&gb_mod_n, a, b, out);
}

void gb_p256_order_inv_fn(const gb_fe *a, gb_fe *out)
{
    fe_inverse_mod(&gb_mod_n, a, out);
}

/* ------------------------------------------------------------------------- */
/* Jacobian group arithmetic                                                  */
/* ------------------------------------------------------------------------- */

void gb_p256_jac_infinity(gb_p256_jacobian *out)
{
    fe_from_u32(1U, &out->x);
    fe_from_u32(1U, &out->y);
    fe_from_u32(0U, &out->z);
}

bool gb_p256_jac_is_infinity(const gb_p256_jacobian *p)
{
    return gb_p256_fe_is_zero(&p->z);
}

void gb_p256_jac_double(const gb_p256_jacobian *p, gb_p256_jacobian *out)
{
    gb_fe xx, yy, yyyy, zz, tmp, s, m, t, two, three, eight;
    gb_fe res_x, res_y, res_z;

    if (gb_p256_jac_is_infinity(p) || gb_p256_fe_is_zero(&p->y)) {
        gb_p256_jac_infinity(out);
        return;
    }

    fe_from_u32(2U, &two);
    fe_from_u32(3U, &three);
    fe_from_u32(8U, &eight);

    gb_p256_fe_sqr(&p->x, &xx);
    gb_p256_fe_sqr(&p->y, &yy);
    gb_p256_fe_sqr(&yy, &yyyy);
    gb_p256_fe_sqr(&p->z, &zz);

    gb_p256_fe_add(&p->x, &yy, &tmp);
    gb_p256_fe_sqr(&tmp, &tmp);
    gb_p256_fe_sub(&tmp, &xx, &tmp);
    gb_p256_fe_sub(&tmp, &yyyy, &tmp);
    gb_p256_fe_mul(&two, &tmp, &s);

    gb_p256_fe_sqr(&zz, &tmp);
    gb_p256_fe_sub(&xx, &tmp, &tmp);
    gb_p256_fe_mul(&three, &tmp, &m);

    gb_p256_fe_sqr(&m, &t);
    gb_p256_fe_mul(&two, &s, &tmp);
    gb_p256_fe_sub(&t, &tmp, &t);
    res_x = t;

    gb_p256_fe_sub(&s, &t, &tmp);
    gb_p256_fe_mul(&m, &tmp, &tmp);
    gb_p256_fe_mul(&eight, &yyyy, &res_y);
    gb_p256_fe_sub(&tmp, &res_y, &res_y);

    gb_p256_fe_add(&p->y, &p->z, &tmp);
    gb_p256_fe_sqr(&tmp, &tmp);
    gb_p256_fe_sub(&tmp, &yy, &tmp);
    gb_p256_fe_sub(&tmp, &zz, &tmp);
    res_z = tmp;

    out->x = res_x;
    out->y = res_y;
    out->z = res_z;
}

void gb_p256_jac_add(const gb_p256_jacobian *a, const gb_p256_jacobian *b,
                     gb_p256_jacobian *out)
{
    gb_fe z1z1, z2z2, u1, u2, s1, s2, h, r, hh, hhh, v, tmp, two;
    gb_fe res_x, res_y, res_z;

    if (gb_p256_jac_is_infinity(a)) {
        *out = *b;
        return;
    }
    if (gb_p256_jac_is_infinity(b)) {
        *out = *a;
        return;
    }

    fe_from_u32(2U, &two);

    gb_p256_fe_sqr(&a->z, &z1z1);
    gb_p256_fe_sqr(&b->z, &z2z2);
    gb_p256_fe_mul(&a->x, &z2z2, &u1);
    gb_p256_fe_mul(&b->x, &z1z1, &u2);
    gb_p256_fe_mul(&a->y, &b->z, &tmp);
    gb_p256_fe_mul(&tmp, &z2z2, &s1);
    gb_p256_fe_mul(&b->y, &a->z, &tmp);
    gb_p256_fe_mul(&tmp, &z1z1, &s2);

    gb_p256_fe_sub(&u2, &u1, &h);
    gb_p256_fe_sub(&s2, &s1, &r);
    if (gb_p256_fe_is_zero(&h)) {
        if (gb_p256_fe_is_zero(&r)) {
            gb_p256_jac_double(a, out);
        } else {
            gb_p256_jac_infinity(out);
        }
        return;
    }

    gb_p256_fe_sqr(&h, &hh);
    gb_p256_fe_mul(&h, &hh, &hhh);
    gb_p256_fe_mul(&u1, &hh, &v);

    gb_p256_fe_sqr(&r, &res_x);
    gb_p256_fe_sub(&res_x, &hhh, &res_x);
    gb_p256_fe_mul(&two, &v, &tmp);
    gb_p256_fe_sub(&res_x, &tmp, &res_x);

    gb_p256_fe_sub(&v, &res_x, &tmp);
    gb_p256_fe_mul(&r, &tmp, &res_y);
    gb_p256_fe_mul(&s1, &hhh, &tmp);
    gb_p256_fe_sub(&res_y, &tmp, &res_y);

    gb_p256_fe_mul(&a->z, &b->z, &tmp);
    gb_p256_fe_mul(&tmp, &h, &res_z);

    out->x = res_x;
    out->y = res_y;
    out->z = res_z;
}

void gb_p256_jac_sub(const gb_p256_jacobian *a, const gb_p256_jacobian *b,
                     gb_p256_jacobian *out)
{
    gb_p256_jacobian neg;
    neg.x = b->x;
    gb_p256_fe_neg(&b->y, &neg.y);
    neg.z = b->z;
    gb_p256_jac_add(a, &neg, out);
}

void gb_p256_jac_mul_fe(const gb_p256_jacobian *p, const gb_fe *scalar,
                        gb_p256_jacobian *out)
{
    gb_p256_jacobian result, addend;
    size_t bit;

    gb_p256_jac_infinity(&result);
    addend = *p;
    for (bit = 0; bit < 256; bit++) {
        if (fe_bit(scalar, bit)) {
            gb_p256_jacobian next;
            gb_p256_jac_add(&result, &addend, &next);
            result = next;
        }
        {
            gb_p256_jacobian doubled;
            gb_p256_jac_double(&addend, &doubled);
            addend = doubled;
        }
    }
    *out = result;
}

void gb_p256_jac_mul_bytes(const gb_p256_jacobian *p, const uint8_t scalar[32],
                           gb_p256_jacobian *out)
{
    gb_fe scalar_fe;
    gb_p256_fe_from_be(scalar, &scalar_fe);
    gb_p256_jac_mul_fe(p, &scalar_fe, out);
}

bool gb_p256_jac_to_point(const gb_p256_jacobian *p, gb_p256_point *out)
{
    gb_fe z_inv, z_inv2, z_inv3, x, y;

    if (gb_p256_jac_is_infinity(p)) {
        return false;
    }
    gb_p256_fe_inv(&p->z, &z_inv);
    gb_p256_fe_sqr(&z_inv, &z_inv2);
    gb_p256_fe_mul(&z_inv2, &z_inv, &z_inv3);
    gb_p256_fe_mul(&p->x, &z_inv2, &x);
    gb_p256_fe_mul(&p->y, &z_inv3, &y);

    gb_p256_fe_to_be(&x, out->x);
    gb_p256_fe_to_be(&y, out->y);
    out->infinity = false;
    return true;
}

void gb_p256_point_to_jac(const gb_p256_point *p, gb_p256_jacobian *out)
{
    if (p->infinity) {
        gb_p256_jac_infinity(out);
        return;
    }
    gb_p256_fe_from_be(p->x, &out->x);
    gb_p256_fe_from_be(p->y, &out->y);
    fe_from_u32(1U, &out->z);
}

/* ------------------------------------------------------------------------- */
/* Curve helpers / public point operations                                    */
/* ------------------------------------------------------------------------- */

static void fe_curve_rhs(const gb_fe *x, gb_fe *out)
{
    gb_fe x2, x3, tmp;

    gb_p256_fe_sqr(x, &x2);
    gb_p256_fe_mul(&x2, x, &x3);
    gb_p256_fe_sub(&x3, x, &tmp);
    gb_p256_fe_sub(&tmp, x, &tmp);
    gb_p256_fe_sub(&tmp, x, &tmp);
    gb_p256_fe_add(&tmp, &gb_fe_b, &tmp);
    *out = tmp;
}

bool gb_p256_is_valid_public_point(const gb_p256_point *point)
{
    gb_fe x, y, lhs, rhs;

    if (point == NULL || point->infinity) {
        return false;
    }
    gb_p256_fe_from_be(point->x, &x);
    gb_p256_fe_from_be(point->y, &y);
    if (fe_cmp(&x, &gb_mod_p.modulus) >= 0 ||
        fe_cmp(&y, &gb_mod_p.modulus) >= 0) {
        return false;
    }
    gb_p256_fe_sqr(&y, &lhs);
    fe_curve_rhs(&x, &rhs);
    return gb_p256_fe_equal(&lhs, &rhs);
}

bool gb_p256_decode_point(const uint8_t *encoded, size_t len,
                          gb_p256_point *out)
{
    if (encoded == NULL || out == NULL || len == 0) {
        return false;
    }

    if (encoded[0] == 0x04U) {
        gb_p256_point point;
        if (len != GB_P256_POINT_UNCOMPRESSED_SIZE) {
            return false;
        }
        point.infinity = false;
        memcpy(point.x, encoded + 1, 32);
        memcpy(point.y, encoded + 33, 32);
        if (!gb_p256_is_valid_public_point(&point)) {
            return false;
        }
        *out = point;
        return true;
    }

    if (encoded[0] == 0x02U || encoded[0] == 0x03U) {
        gb_fe x, rhs, y, y_squared;
        bool want_odd;
        if (len != GB_P256_POINT_COMPRESSED_SIZE) {
            return false;
        }
        gb_p256_fe_from_be(encoded + 1, &x);
        if (fe_cmp(&x, &gb_mod_p.modulus) >= 0) {
            return false;
        }
        fe_curve_rhs(&x, &rhs);
        fe_power_mod(&gb_mod_p, &rhs, &gb_fe_sqrt_exp, &y);
        gb_p256_fe_sqr(&y, &y_squared);
        if (!gb_p256_fe_equal(&y_squared, &rhs)) {
            return false;
        }
        want_odd = encoded[0] == 0x03U;
        if (gb_p256_fe_is_odd(&y) != want_odd) {
            gb_p256_fe_neg(&y, &y);
        }
        out->infinity = false;
        gb_p256_fe_to_be(&x, out->x);
        gb_p256_fe_to_be(&y, out->y);
        return true;
    }

    return false;
}

bool gb_p256_encode_compressed(const gb_p256_point *point, uint8_t out[33])
{
    if (point == NULL || out == NULL) {
        return false;
    }
    if (!gb_p256_is_valid_public_point(point)) {
        return false;
    }
    out[0] = (point->y[31] & 1U) != 0 ? 0x03U : 0x02U;
    memcpy(out + 1, point->x, 32);
    return true;
}

bool gb_p256_encode_uncompressed(const gb_p256_point *point, uint8_t out[65])
{
    if (point == NULL || out == NULL) {
        return false;
    }
    if (!gb_p256_is_valid_public_point(point)) {
        return false;
    }
    out[0] = 0x04U;
    memcpy(out + 1, point->x, 32);
    memcpy(out + 33, point->y, 32);
    return true;
}

bool gb_p256_scalar_is_valid(const uint8_t scalar[32])
{
    gb_fe value;

    if (scalar == NULL) {
        return false;
    }
    gb_p256_fe_from_be(scalar, &value);
    if (gb_p256_fe_is_zero(&value)) {
        return false;
    }
    return fe_cmp(&value, &gb_mod_n.modulus) < 0;
}

bool gb_p256_scalar_reduce(const uint8_t *bytes, size_t len, uint8_t out[32])
{
    gb_fe acc;
    size_t i, j;

    if (out == NULL) {
        return false;
    }
    if (bytes == NULL && len > 0) {
        return false;
    }
    fe_from_u32(0U, &acc);
    for (i = 0; i < len; i++) {
        for (j = 0; j < 8; j++) {
            gb_fe doubled;
            fe_add_mod(&gb_mod_n, &acc, &acc, &doubled);
            acc = doubled;
        }
        {
            gb_fe byte_value, sum;
            fe_from_u32((uint32_t)bytes[i], &byte_value);
            fe_add_mod(&gb_mod_n, &acc, &byte_value, &sum);
            acc = sum;
        }
    }
    gb_p256_fe_to_be(&acc, out);
    return true;
}

static void point_set_infinity(gb_p256_point *out)
{
    if (out != NULL) {
        memset(out->x, 0, sizeof(out->x));
        memset(out->y, 0, sizeof(out->y));
        out->infinity = true;
    }
}

bool gb_p256_public_key(const uint8_t scalar[32], gb_p256_point *out)
{
    gb_p256_jacobian base, result;

    if (out == NULL) {
        return false;
    }
    point_set_infinity(out);
    if (!gb_p256_scalar_is_valid(scalar)) {
        return false;
    }
    gb_p256_point_to_jac(&gb_p256_generator_point, &base);
    gb_p256_jac_mul_bytes(&base, scalar, &result);
    if (!gb_p256_jac_to_point(&result, out)) {
        point_set_infinity(out);
        return false;
    }
    return true;
}

bool gb_p256_ecdh(const uint8_t scalar[32], const gb_p256_point *peer,
                  uint8_t secret_x[32])
{
    gb_p256_jacobian base, result;
    gb_p256_point shared;

    if (secret_x == NULL) {
        return false;
    }
    memset(secret_x, 0, 32);
    if (peer == NULL || !gb_p256_scalar_is_valid(scalar)) {
        return false;
    }
    if (!gb_p256_is_valid_public_point(peer)) {
        return false;
    }
    gb_p256_point_to_jac(peer, &base);
    gb_p256_jac_mul_bytes(&base, scalar, &result);
    if (!gb_p256_jac_to_point(&result, &shared)) {
        return false;
    }
    memcpy(secret_x, shared.x, 32);
    return true;
}

/* ------------------------------------------------------------------------- */
/* ECDSA P-256 signing                                                        */
/* ------------------------------------------------------------------------- */

bool gb_p256_ecdsa_sign(const uint8_t priv[32], const uint8_t digest[32],
                        const uint8_t *k, uint8_t rs[64])
{
    gb_fe d, e, k_fe;
    gb_p256_jacobian base;
    size_t attempt;

    if (priv == NULL || digest == NULL || rs == NULL) {
        return false;
    }

    gb_p256_fe_from_be(priv, &d);
    if (gb_p256_fe_is_zero(&d) ||
        fe_cmp(&d, &gb_mod_n.modulus) >= 0) {
        return false;
    }

    gb_p256_fe_from_be(digest, &e);
    gb_p256_order_reduce_once(&e, &e);

    gb_p256_point_to_jac(&gb_p256_generator_point, &base);

    for (attempt = 0; attempt < 128; attempt++) {
        gb_fe x, r_candidate;
        gb_fe rd_candidate, sum_candidate, k_inv_candidate, s_candidate;
        gb_p256_jacobian point;
        gb_p256_point affine;

        if (k != NULL) {
            if (attempt > 0) {
                return false;
            }
            gb_p256_fe_from_be(k, &k_fe);
            if (gb_p256_fe_is_zero(&k_fe) ||
                fe_cmp(&k_fe, &gb_mod_n.modulus) >= 0) {
                return false;
            }
        } else {
            uint8_t random_scalar[32];
            gb_platform_random(random_scalar, sizeof(random_scalar));
            gb_p256_fe_from_be(random_scalar, &k_fe);
            if (gb_p256_fe_is_zero(&k_fe) ||
                fe_cmp(&k_fe, &gb_mod_n.modulus) >= 0) {
                continue;
            }
        }

        gb_p256_jac_mul_fe(&base, &k_fe, &point);
        if (!gb_p256_jac_to_point(&point, &affine)) {
            if (k != NULL) {
                return false;
            }
            continue;
        }
        gb_p256_fe_from_be(affine.x, &x);
        gb_p256_order_reduce_once(&x, &r_candidate);
        if (gb_p256_fe_is_zero(&r_candidate)) {
            if (k != NULL) {
                return false;
            }
            continue;
        }

        gb_p256_order_mul_fn(&r_candidate, &d, &rd_candidate);
        gb_p256_order_add_fn(&e, &rd_candidate, &sum_candidate);
        gb_p256_order_inv_fn(&k_fe, &k_inv_candidate);
        gb_p256_order_mul_fn(&k_inv_candidate, &sum_candidate, &s_candidate);
        if (gb_p256_fe_is_zero(&s_candidate)) {
            if (k != NULL) {
                return false;
            }
            continue;
        }

        gb_p256_fe_to_be(&r_candidate, rs);
        gb_p256_fe_to_be(&s_candidate, rs + 32);
        return true;
    }
    return false;
}
