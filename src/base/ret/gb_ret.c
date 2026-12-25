/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/ret/gb_ret.h>

typedef struct
{
    GbRet ret;
    const char *description;
} GbRetDescription;

static const GbRetDescription kGbRetDescriptions[] =
{
    { GB_BASE_RET_OK,                    "ok" },
    { GB_BASE_RET_E_UNKNOWN,             "unknown error" },
    { GB_BASE_RET_E_PARAM_INVALID,       "invalid parameter" },
    { GB_BASE_RET_E_NULL_PTR,            "null pointer" },
    { GB_BASE_RET_E_NOT_INIT,            "not initialized" },
    { GB_BASE_RET_E_NOT_IMPLEMENT,       "not implemented" },
    { GB_BASE_RET_E_NOT_SUPPORT,         "not supported" },
    { GB_BASE_RET_E_NOT_FOUND,           "not found" },
    { GB_BASE_RET_E_OUT_OF_RANGE,        "out of range" },
    { GB_BASE_RET_E_ACCESS,              "access denied" },
    { GB_BASE_RET_E_EXCEED_MAX,          "exceeded maximum" },
    { GB_BASE_RET_E_NOT_EXIST,           "does not exist" },
    { GB_BASE_RET_E_NO_MEMORY,           "no memory" },
    { GB_BASE_RET_E_OUT_OF_MEMORY,       "out of memory" },
    { GB_BASE_RET_E_MALLOC_FAIL,         "allocation failed" },
    { GB_BASE_RET_E_EMPTY,               "empty" },
    { GB_BASE_RET_E_FULL,                "full" },
    { GB_BASE_RET_E_NOT_ENOUGH,          "not enough" },
    { GB_BASE_RET_E_BUFFER_FULL,         "buffer full" },
    { GB_BASE_RET_E_BUFFER_EMPTY,        "buffer empty" },
    { GB_BASE_RET_E_BUFFER_OVERFLOW,     "buffer overflow" },
    { GB_BASE_RET_E_BUFFER_OVERFLOW_LOW, "buffer overflow (low level)" },
    { GB_BASE_RET_E_BUFFER_TRUNCATED,    "buffer truncated" },
    { GB_BASE_RET_E_BUFFER_CORRUPTED,    "buffer corrupted" },
    { GB_BASE_RET_E_INVALID_ARGUMENT,    "invalid argument" },
    { GB_BASE_RET_E_INVALID_PARAM,       "invalid parameter value" },
    { GB_BASE_RET_E_INVALID_DATA,        "invalid data" },
    { GB_BASE_RET_E_PARSE_FAIL,          "parse failed" },
    { GB_BASE_RET_E_INVALID_FORMAT,      "invalid format" },
    { GB_BASE_RET_E_XML_INVALID,         "invalid XML" },
    { GB_BASE_RET_E_TIMEOUT,             "timeout" },
    { GB_BASE_RET_E_BUSY,                "busy" },
    { GB_BASE_RET_E_INTERRUPTED,         "interrupted" },
    { GB_BASE_RET_E_IO,                  "I/O error" },
    { GB_BASE_RET_E_EXIST,               "already exists" },
    { GB_BASE_RET_E_JSON_ERROR,          "JSON error" },
    { GB_BASE_RET_E_TLV8_ERROR,          "TLV8 error" },
    { GB_BASE_RET_E_URL_INVALID,         "invalid URL" }
};

const char *GbRet_GetDescription(GbRet ret)
{
    size_t i = 0;

    for (i = 0; i < sizeof(kGbRetDescriptions) / sizeof(kGbRetDescriptions[0]); ++i)
    {
        if (kGbRetDescriptions[i].ret == ret)
        {
            return kGbRetDescriptions[i].description;
        }
    }

    return "unknown error";
}
