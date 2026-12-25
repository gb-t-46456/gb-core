/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_TINY_RET_H
#define GB_BASE_TINY_RET_H

#include <gbcore/base/portable/gb_api.h>
#include <gbcore/base/portable/gb_typedef.h>

GB_BEGIN_DECLS

/*
 * GbRet is a 32-bit result code:
 *
 *   bit 31      severity     0 = success, 1 = failure
 *   bits 29-30  error level  (reserved, currently always 0)
 *   bits 0-28   error code
 *
 * Successful calls return codes >= 0, failures < 0.  Always test with
 * GB_BASE_RET_SUCCEEDED / GB_BASE_RET_FAILED instead of comparing to 0.
 */
typedef int32_t GbRet;

#define GB_BASE_RET_CODE_MASK   0x1FFFFFFF
#define GB_BASE_RET_LEVEL_MASK  0x60000000
#define GB_BASE_RET_FAIL_MASK   0x80000000

#define MAKE_RET(code)           ((GbRet)(code))
#define GB_BASE_RET_GET_CODE(r) ((int32_t)((r) & GB_BASE_RET_CODE_MASK))

#define GB_BASE_RET_SUCCEEDED(r) ((r) >= 0)
#define GB_BASE_RET_FAILED(r)    ((r) < 0)

/* Compatibility aliases used by older gb-core base releases. */
#define GB_RET_SUCCEEDED(r) GB_BASE_RET_SUCCEEDED(r)
#define GB_RET_FAILED(r)    GB_BASE_RET_FAILED(r)
#define GB_BASE_RET_CODE(r) GB_BASE_RET_GET_CODE(r)

/* Success. */
#define GB_BASE_RET_OK                        MAKE_RET(0)

/* Generic failures. */
#define GB_BASE_RET_E_UNKNOWN                 MAKE_RET(-1)
#define GB_BASE_RET_E_PARAM_INVALID           MAKE_RET(-2)
#define GB_BASE_RET_E_NULL_PTR                MAKE_RET(-3)
#define GB_BASE_RET_E_NOT_INIT                MAKE_RET(-4)
#define GB_BASE_RET_E_NOT_IMPLEMENT           MAKE_RET(-5)
#define GB_BASE_RET_E_NOT_SUPPORT             MAKE_RET(-6)
#define GB_BASE_RET_E_NOT_FOUND               MAKE_RET(-7)
#define GB_BASE_RET_E_OUT_OF_RANGE            MAKE_RET(-8)
#define GB_BASE_RET_E_ACCESS                  MAKE_RET(-9)
#define GB_BASE_RET_E_EXCEED_MAX              MAKE_RET(-10)
#define GB_BASE_RET_E_NOT_EXIST               MAKE_RET(-11)

/* Memory. */
#define GB_BASE_RET_E_NO_MEMORY               MAKE_RET(-12)
#define GB_BASE_RET_E_OUT_OF_MEMORY           MAKE_RET(-13)
#define GB_BASE_RET_E_MALLOC_FAIL             MAKE_RET(-14)

/* GbBuffer and container. */
#define GB_BASE_RET_E_EMPTY                   MAKE_RET(-15)
#define GB_BASE_RET_E_FULL                    MAKE_RET(-16)
#define GB_BASE_RET_E_NOT_ENOUGH              MAKE_RET(-17)
#define GB_BASE_RET_E_BUFFER_FULL             MAKE_RET(-18)
#define GB_BASE_RET_E_BUFFER_EMPTY            MAKE_RET(-19)
#define GB_BASE_RET_E_BUFFER_OVERFLOW         MAKE_RET(-20)
#define GB_BASE_RET_E_BUFFER_OVERFLOW_LOW     MAKE_RET(-21)
#define GB_BASE_RET_E_BUFFER_TRUNCATED        MAKE_RET(-22)
#define GB_BASE_RET_E_BUFFER_CORRUPTED        MAKE_RET(-23)

/* Parsing. */
#define GB_BASE_RET_E_INVALID_ARGUMENT        MAKE_RET(-24)
#define GB_BASE_RET_E_INVALID_PARAM           MAKE_RET(-25)
#define GB_BASE_RET_E_INVALID_DATA            MAKE_RET(-26)
#define GB_BASE_RET_E_PARSE_FAIL              MAKE_RET(-27)
#define GB_BASE_RET_E_INVALID_FORMAT          MAKE_RET(-28)
#define GB_BASE_RET_E_XML_INVALID             MAKE_RET(-29)

/* Runtime / system. */
#define GB_BASE_RET_E_TIMEOUT                 MAKE_RET(-30)
#define GB_BASE_RET_E_BUSY                    MAKE_RET(-31)
#define GB_BASE_RET_E_INTERRUPTED             MAKE_RET(-32)
#define GB_BASE_RET_E_IO                      MAKE_RET(-33)
#define GB_BASE_RET_E_EXIST                   MAKE_RET(-34)

/* Reserved for library-specific use (JSON, TLV8, ...). */
#define GB_BASE_RET_E_JSON_ERROR              MAKE_RET(-40)
#define GB_BASE_RET_E_TLV8_ERROR              MAKE_RET(-41)
#define GB_BASE_RET_E_URL_INVALID             MAKE_RET(-42)

/* Descriptive names for result codes; never returns NULL. */
GB_BASE_API const char *GbRet_GetDescription(GbRet ret);

GB_END_DECLS

#endif /* GB_BASE_TINY_RET_H */
