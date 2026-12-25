/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/json/gb_json_decoder.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_boolean.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_tokenizer.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/portable/gb_alloc.h>

#include <errno.h>

#define GB_JSON_DECODER_NUMBER_BUFFER 128U

static bool json_decoder_is_whitespace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int json_decoder_hex_value(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }

    return -1;
}

static GbRet json_decoder_read_hex4(const char *text,
                                           size_t length,
                                           size_t *index,
                                           uint32_t *value)
{
    uint32_t result = 0;
    size_t i = 0;

    if (*index + 4U > length)
    {
        return GB_BASE_RET_E_INVALID_DATA;
    }

    for (i = 0; i < 4U; ++i)
    {
        int digit = json_decoder_hex_value(text[*index + i]);

        if (digit < 0)
        {
            return GB_BASE_RET_E_INVALID_DATA;
        }

        result = (result << 4) | (uint32_t)digit;
    }

    *index += 4U;
    *value = result;

    return GB_BASE_RET_OK;
}

static GbRet json_decoder_write_utf8(char *out, size_t capacity, size_t *offset, uint32_t codepoint)
{
    size_t o = *offset;

    if (codepoint <= 0x7FU)
    {
        if (o + 1U > capacity)
        {
            return GB_BASE_RET_E_INVALID_DATA;
        }
        out[o++] = (char)codepoint;
    }
    else if (codepoint <= 0x7FFU)
    {
        if (o + 2U > capacity)
        {
            return GB_BASE_RET_E_INVALID_DATA;
        }
        out[o++] = (char)(0xC0U | (codepoint >> 6));
        out[o++] = (char)(0x80U | (codepoint & 0x3FU));
    }
    else if (codepoint <= 0xFFFFU)
    {
        if (o + 3U > capacity)
        {
            return GB_BASE_RET_E_INVALID_DATA;
        }
        out[o++] = (char)(0xE0U | (codepoint >> 12));
        out[o++] = (char)(0x80U | ((codepoint >> 6) & 0x3FU));
        out[o++] = (char)(0x80U | (codepoint & 0x3FU));
    }
    else if (codepoint <= 0x10FFFFU)
    {
        if (o + 4U > capacity)
        {
            return GB_BASE_RET_E_INVALID_DATA;
        }
        out[o++] = (char)(0xF0U | (codepoint >> 18));
        out[o++] = (char)(0x80U | ((codepoint >> 12) & 0x3FU));
        out[o++] = (char)(0x80U | ((codepoint >> 6) & 0x3FU));
        out[o++] = (char)(0x80U | (codepoint & 0x3FU));
    }
    else
    {
        return GB_BASE_RET_E_INVALID_DATA;
    }

    *offset = o;
    return GB_BASE_RET_OK;
}

/* Decode the escapes of a JSON string body (the text between the quotes).
 * The output is NUL terminated and its length excludes the terminator. */
static GbRet json_decoder_unescape(const char *text,
                                          size_t length,
                                          char **out,
                                          size_t *out_length)
{
    char *buffer = NULL;
    size_t i = 0;
    size_t o = 0;

    if (text == NULL || out == NULL || out_length == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    /* Every escape sequence produces at most as many bytes as it occupies
     * (six for \uXXXX, up to four UTF-8 bytes), so length is enough. */
    buffer = (char *)gb_malloc(length + 1U);
    if (buffer == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    while (i < length)
    {
        char c = text[i];

        if (c != '\\')
        {
            buffer[o++] = c;
            ++i;
            continue;
        }

        if (i + 1U >= length)
        {
            gb_free(buffer);
            return GB_BASE_RET_E_INVALID_DATA;
        }

        ++i;
        c = text[i];

        switch (c)
        {
            case '"':
            case '\\':
            case '/':
                buffer[o++] = c;
                ++i;
                break;

            case 'b':
                buffer[o++] = '\b';
                ++i;
                break;

            case 'f':
                buffer[o++] = '\f';
                ++i;
                break;

            case 'n':
                buffer[o++] = '\n';
                ++i;
                break;

            case 'r':
                buffer[o++] = '\r';
                ++i;
                break;

            case 't':
                buffer[o++] = '\t';
                ++i;
                break;

            case 'u':
            {
                uint32_t codepoint = 0;
                GbRet ret = GB_BASE_RET_OK;

                ++i;
                ret = json_decoder_read_hex4(text, length, &i, &codepoint);
                if (ret != GB_BASE_RET_OK)
                {
                    gb_free(buffer);
                    return ret;
                }

                if (codepoint >= 0xD800U && codepoint <= 0xDBFFU)
                {
                    uint32_t low = 0;

                    if (i + 2U > length || text[i] != '\\' || text[i + 1U] != 'u')
                    {
                        gb_free(buffer);
                        return GB_BASE_RET_E_INVALID_DATA;
                    }

                    i += 2U;
                    ret = json_decoder_read_hex4(text, length, &i, &low);
                    if (ret != GB_BASE_RET_OK || low < 0xDC00U || low > 0xDFFFU)
                    {
                        gb_free(buffer);
                        return GB_BASE_RET_E_INVALID_DATA;
                    }

                    codepoint = 0x10000U + ((codepoint - 0xD800U) << 10) + (low - 0xDC00U);
                }
                else if (codepoint >= 0xDC00U && codepoint <= 0xDFFFU)
                {
                    gb_free(buffer);
                    return GB_BASE_RET_E_INVALID_DATA;
                }

                ret = json_decoder_write_utf8(buffer, length, &o, codepoint);
                if (ret != GB_BASE_RET_OK)
                {
                    gb_free(buffer);
                    return ret;
                }
                break;
            }

            default:
                gb_free(buffer);
                return GB_BASE_RET_E_INVALID_DATA;
        }
    }

    buffer[o] = '\0';
    *out = buffer;
    *out_length = o;

    return GB_BASE_RET_OK;
}

static GbRet json_decoder_parse_number(const char *text,
                                              size_t length,
                                              GbJsonNumber **out)
{
    char buffer[GB_JSON_DECODER_NUMBER_BUFFER];
    bool is_float = false;
    size_t i = 0;

    if (text == NULL || out == NULL || length == 0 || length >= sizeof(buffer))
    {
        return GB_BASE_RET_E_INVALID_DATA;
    }

    memcpy(buffer, text, length);
    buffer[length] = '\0';

    for (i = 0; i < length; ++i)
    {
        if (buffer[i] == '.' || buffer[i] == 'e' || buffer[i] == 'E')
        {
            is_float = true;
            break;
        }
    }

    if (!is_float)
    {
        char *end = NULL;
        long long value = 0;

        errno = 0;
        value = strtoll(buffer, &end, 10);

        if (end == buffer + length && errno == 0 &&
            value >= (long long)INT32_MIN && value <= (long long)INT32_MAX)
        {
            *out = GbJsonNumber_NewInteger((int32_t)value);
            return (*out != NULL) ? GB_BASE_RET_OK : GB_BASE_RET_E_NO_MEMORY;
        }
    }

    {
        char *end = NULL;
        double value = 0.0;

        errno = 0;
        value = strtod(buffer, &end);

        if (end != buffer + length)
        {
            return GB_BASE_RET_E_INVALID_DATA;
        }

        *out = GbJsonNumber_NewFloat(value);
        return (*out != NULL) ? GB_BASE_RET_OK : GB_BASE_RET_E_NO_MEMORY;
    }
}

static GbRet json_decoder_parse_object(GbJsonTokenizer *tokenizer,
                                              GbJsonObject **out);
static GbRet json_decoder_parse_array(GbJsonTokenizer *tokenizer,
                                             GbJsonArray **out);

static GbRet json_decoder_parse_string_value(GbJsonTokenizer *tokenizer,
                                                    GbJsonToken *token,
                                                    GbJsonValue **out)
{
    char *text = NULL;
    size_t text_length = 0;
    GbJsonString *string = NULL;
    GbJsonValue *value = NULL;
    GbRet ret = GB_BASE_RET_OK;

    ret = json_decoder_unescape(tokenizer->string + token->offset + 1U,
                                token->length - 2U,
                                &text,
                                &text_length);
    if (ret != GB_BASE_RET_OK)
    {
        return ret;
    }

    string = GbJsonString_NewLength(text, text_length);
    gb_free(text);

    if (string == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    GbJsonTokenizer_Pop(tokenizer);

    value = GbJsonValue_NewValue(GB_JSON_STRING, string);
    if (value == NULL)
    {
        GbJsonString_Delete(string);
        return GB_BASE_RET_E_NO_MEMORY;
    }

    *out = value;
    return GB_BASE_RET_OK;
}

static GbRet json_decoder_parse_number_value(GbJsonTokenizer *tokenizer,
                                                    GbJsonToken *token,
                                                    GbJsonValue **out)
{
    GbJsonNumber *number = NULL;
    GbJsonValue *value = NULL;
    GbRet ret = GB_BASE_RET_OK;

    ret = json_decoder_parse_number(tokenizer->string + token->offset,
                                    token->length,
                                    &number);
    if (ret != GB_BASE_RET_OK)
    {
        return ret;
    }

    GbJsonTokenizer_Pop(tokenizer);

    value = GbJsonValue_NewValue(GB_JSON_NUMBER, number);
    if (value == NULL)
    {
        GbJsonNumber_Delete(number);
        return GB_BASE_RET_E_NO_MEMORY;
    }

    *out = value;
    return GB_BASE_RET_OK;
}

static GbRet json_decoder_decode_value(GbJsonTokenizer *tokenizer, GbJsonValue **out)
{
    GbJsonToken *token = GbJsonTokenizer_Head(tokenizer);

    if (token == NULL)
    {
        return GB_BASE_RET_E_PARSE_FAIL;
    }

    switch (token->type)
    {
        case GB_JSON_TOKEN_OBJECT_START:
        {
            GbJsonObject *object = NULL;
            GbJsonValue *value = NULL;
            GbRet ret = json_decoder_parse_object(tokenizer, &object);

            if (ret != GB_BASE_RET_OK)
            {
                return ret;
            }

            value = GbJsonValue_NewObject(object);
            if (value == NULL)
            {
                return GB_BASE_RET_E_NO_MEMORY;
            }

            *out = value;
            return GB_BASE_RET_OK;
        }

        case GB_JSON_TOKEN_ARRAY_START:
        {
            GbJsonArray *array = NULL;
            GbJsonValue *value = NULL;
            GbRet ret = json_decoder_parse_array(tokenizer, &array);

            if (ret != GB_BASE_RET_OK)
            {
                return ret;
            }

            value = GbJsonValue_NewArray(array);
            if (value == NULL)
            {
                return GB_BASE_RET_E_NO_MEMORY;
            }

            *out = value;
            return GB_BASE_RET_OK;
        }

        case GB_JSON_TOKEN_STRING:
            return json_decoder_parse_string_value(tokenizer, token, out);

        case GB_JSON_TOKEN_NUMBER:
            return json_decoder_parse_number_value(tokenizer, token, out);

        case GB_JSON_TOKEN_TRUE:
        case GB_JSON_TOKEN_FALSE:
        {
            GbJsonValue *value = GbJsonValue_NewBoolean(token->type == GB_JSON_TOKEN_TRUE);

            if (value == NULL)
            {
                return GB_BASE_RET_E_NO_MEMORY;
            }

            GbJsonTokenizer_Pop(tokenizer);
            *out = value;
            return GB_BASE_RET_OK;
        }

        case GB_JSON_TOKEN_NULL:
        {
            GbJsonValue *value = GbJsonValue_NewNull();

            if (value == NULL)
            {
                return GB_BASE_RET_E_NO_MEMORY;
            }

            GbJsonTokenizer_Pop(tokenizer);
            *out = value;
            return GB_BASE_RET_OK;
        }

        default:
            return GB_BASE_RET_E_PARSE_FAIL;
    }
}

static GbRet json_decoder_parse_object(GbJsonTokenizer *tokenizer, GbJsonObject **out)
{
    GbJsonObject *object = NULL;
    GbJsonToken *token = GbJsonTokenizer_Head(tokenizer);

    if (token == NULL || token->type != GB_JSON_TOKEN_OBJECT_START)
    {
        return GB_BASE_RET_E_PARSE_FAIL;
    }

    GbJsonTokenizer_Pop(tokenizer);

    object = GbJsonObject_New();
    if (object == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    token = GbJsonTokenizer_Head(tokenizer);
    if (token != NULL && token->type == GB_JSON_TOKEN_OBJECT_END)
    {
        GbJsonTokenizer_Pop(tokenizer);
        *out = object;
        return GB_BASE_RET_OK;
    }

    while (true)
    {
        char *key = NULL;
        size_t key_length = 0;
        GbJsonValue *value = NULL;
        GbRet ret = GB_BASE_RET_OK;

        token = GbJsonTokenizer_Head(tokenizer);
        if (token == NULL || token->type != GB_JSON_TOKEN_STRING)
        {
            GbJsonObject_Delete(object);
            return GB_BASE_RET_E_PARSE_FAIL;
        }

        ret = json_decoder_unescape(tokenizer->string + token->offset + 1U,
                                    token->length - 2U,
                                    &key,
                                    &key_length);
        if (ret != GB_BASE_RET_OK)
        {
            GbJsonObject_Delete(object);
            return ret;
        }

        GbJsonTokenizer_Pop(tokenizer);

        if (memchr(key, '\0', key_length) != NULL)
        {
            /* C strings cannot represent a key with an embedded NUL. */
            gb_free(key);
            GbJsonObject_Delete(object);
            return GB_BASE_RET_E_INVALID_DATA;
        }

        token = GbJsonTokenizer_Head(tokenizer);
        if (token == NULL || token->type != GB_JSON_TOKEN_COLON)
        {
            gb_free(key);
            GbJsonObject_Delete(object);
            return GB_BASE_RET_E_PARSE_FAIL;
        }

        GbJsonTokenizer_Pop(tokenizer);

        ret = json_decoder_decode_value(tokenizer, &value);
        if (ret != GB_BASE_RET_OK)
        {
            gb_free(key);
            GbJsonObject_Delete(object);
            return ret;
        }

        ret = GbJsonObject_PutValue(object, key, value);
        gb_free(key);

        if (ret != GB_BASE_RET_OK)
        {
            GbJsonValue_Delete(value);
            GbJsonObject_Delete(object);
            return ret;
        }

        token = GbJsonTokenizer_Head(tokenizer);
        if (token == NULL)
        {
            GbJsonObject_Delete(object);
            return GB_BASE_RET_E_PARSE_FAIL;
        }

        if (token->type == GB_JSON_TOKEN_COMMA)
        {
            GbJsonTokenizer_Pop(tokenizer);
            continue;
        }

        if (token->type == GB_JSON_TOKEN_OBJECT_END)
        {
            GbJsonTokenizer_Pop(tokenizer);
            *out = object;
            return GB_BASE_RET_OK;
        }

        GbJsonObject_Delete(object);
        return GB_BASE_RET_E_PARSE_FAIL;
    }
}

static GbRet json_decoder_parse_array(GbJsonTokenizer *tokenizer, GbJsonArray **out)
{
    GbJsonArray *array = NULL;
    GbJsonToken *token = GbJsonTokenizer_Head(tokenizer);

    if (token == NULL || token->type != GB_JSON_TOKEN_ARRAY_START)
    {
        return GB_BASE_RET_E_PARSE_FAIL;
    }

    GbJsonTokenizer_Pop(tokenizer);

    array = GbJsonArray_New();
    if (array == NULL)
    {
        return GB_BASE_RET_E_NO_MEMORY;
    }

    token = GbJsonTokenizer_Head(tokenizer);
    if (token != NULL && token->type == GB_JSON_TOKEN_ARRAY_END)
    {
        GbJsonTokenizer_Pop(tokenizer);
        *out = array;
        return GB_BASE_RET_OK;
    }

    while (true)
    {
        GbJsonValue *value = NULL;
        GbRet ret = json_decoder_decode_value(tokenizer, &value);

        if (ret != GB_BASE_RET_OK)
        {
            GbJsonArray_Delete(array);
            return ret;
        }

        ret = GbJsonArray_AddValue(array, value);
        if (ret != GB_BASE_RET_OK)
        {
            GbJsonValue_Delete(value);
            GbJsonArray_Delete(array);
            return ret;
        }

        token = GbJsonTokenizer_Head(tokenizer);
        if (token == NULL)
        {
            GbJsonArray_Delete(array);
            return GB_BASE_RET_E_PARSE_FAIL;
        }

        if (token->type == GB_JSON_TOKEN_COMMA)
        {
            GbJsonTokenizer_Pop(tokenizer);
            continue;
        }

        if (token->type == GB_JSON_TOKEN_ARRAY_END)
        {
            GbJsonTokenizer_Pop(tokenizer);
            *out = array;
            return GB_BASE_RET_OK;
        }

        GbJsonArray_Delete(array);
        return GB_BASE_RET_E_PARSE_FAIL;
    }
}

/* Locate the end of the first complete top level object. */
static JsonDecoderStatus json_decoder_scan(const char *data,
                                           size_t length,
                                           size_t *consumed,
                                           bool require_end)
{
    size_t i = 0;
    size_t depth = 0;
    bool in_string = false;
    bool escaped = false;
    bool closed = false;

    while (i < length && json_decoder_is_whitespace(data[i]))
    {
        ++i;
    }

    if (i >= length)
    {
        return GB_JSON_DECODER_STATUS_INCOMPLETE;
    }

    if (data[i] != '{')
    {
        return GB_JSON_DECODER_STATUS_INVALID;
    }

    for (; i < length; ++i)
    {
        char c = data[i];

        if (in_string)
        {
            if (escaped)
            {
                escaped = false;
            }
            else if (c == '\\')
            {
                escaped = true;
            }
            else if (c == '"')
            {
                in_string = false;
            }
            continue;
        }

        if (c == '"')
        {
            in_string = true;
        }
        else if (c == '{' || c == '[')
        {
            ++depth;
        }
        else if (c == '}' || c == ']')
        {
            if (depth == 0)
            {
                return GB_JSON_DECODER_STATUS_INVALID;
            }

            --depth;
            if (depth == 0)
            {
                ++i;
                closed = true;
                break;
            }
        }
    }

    if (!closed)
    {
        return GB_JSON_DECODER_STATUS_INCOMPLETE;
    }

    if (require_end)
    {
        while (i < length && json_decoder_is_whitespace(data[i]))
        {
            ++i;
        }

        if (i != length)
        {
            return GB_JSON_DECODER_STATUS_INVALID;
        }
    }

    *consumed = i;
    return GB_JSON_DECODER_STATUS_OK;
}

static JsonDecoderStatus json_decoder_status_from_ret(GbRet ret)
{
    return (ret == GB_BASE_RET_E_NO_MEMORY)
        ? GB_JSON_DECODER_STATUS_NO_MEMORY
        : GB_JSON_DECODER_STATUS_INVALID;
}

static GbJsonObject *json_decoder_decode_document(GbJsonDecoder *decoder,
                                                size_t length,
                                                JsonDecoderStatus *status)
{
    GbJsonTokenizer tokenizer;
    GbJsonObject *object = NULL;
    GbRet ret = GB_BASE_RET_OK;

    if (status != NULL)
    {
        *status = GB_JSON_DECODER_STATUS_INVALID;
    }

    ret = GbJsonTokenizer_Construct(&tokenizer);
    if (ret != GB_BASE_RET_OK)
    {
        return NULL;
    }

    ret = GbJsonTokenizer_Parse(&tokenizer, (const char *)decoder->input.bytes, length);
    if (ret != GB_BASE_RET_OK)
    {
        GbJsonTokenizer_Dispose(&tokenizer);
        return NULL;
    }

    ret = json_decoder_parse_object(&tokenizer, &object);
    if (ret != GB_BASE_RET_OK)
    {
        GbJsonTokenizer_Dispose(&tokenizer);
        if (status != NULL)
        {
            *status = json_decoder_status_from_ret(ret);
        }
        return NULL;
    }

    if (GbJsonTokenizer_Head(&tokenizer) != NULL)
    {
        GbJsonObject_Delete(object);
        object = NULL;
    }

    GbJsonTokenizer_Dispose(&tokenizer);

    if (status != NULL)
    {
        *status = (object != NULL) ? GB_JSON_DECODER_STATUS_OK : GB_JSON_DECODER_STATUS_INVALID;
    }

    return object;
}

GbRet GbJsonDecoder_Construct(GbJsonDecoder *decoder)
{
    GbRet ret = GB_BASE_RET_OK;

    if (decoder == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    memset(decoder, 0, sizeof(GbJsonDecoder));

    ret = GbBuffer_Construct(&decoder->input, 128U);
    if (ret != GB_BASE_RET_OK)
    {
        return ret;
    }

    decoder->constructed = true;
    return GB_BASE_RET_OK;
}

void GbJsonDecoder_Dispose(GbJsonDecoder *decoder)
{
    if (decoder == NULL)
    {
        return;
    }

    GbBuffer_Dispose(&decoder->input);
    decoder->constructed = false;
}

GbJsonDecoder *GbJsonDecoder_New(void)
{
    GbJsonDecoder *decoder = (GbJsonDecoder *)gb_malloc(sizeof(GbJsonDecoder));

    if (decoder == NULL)
    {
        return NULL;
    }

    if (GbJsonDecoder_Construct(decoder) != GB_BASE_RET_OK)
    {
        gb_free(decoder);
        return NULL;
    }

    return decoder;
}

void GbJsonDecoder_Delete(GbJsonDecoder *decoder)
{
    if (decoder == NULL)
    {
        return;
    }

    GbJsonDecoder_Dispose(decoder);
    gb_free(decoder);
}

GbRet GbJsonDecoder_Feed(GbJsonDecoder *decoder, const void *data, size_t length)
{
    if (decoder == NULL)
    {
        return GB_BASE_RET_E_NULL_PTR;
    }

    return GbBuffer_Append(&decoder->input, data, length);
}

GbJsonObject *GbJsonDecoder_Parse(GbJsonDecoder *decoder, const char *string, JsonDecoderStatus *status)
{
    size_t consumed = 0;
    JsonDecoderStatus scan_status = GB_JSON_DECODER_STATUS_INVALID;

    if (status != NULL)
    {
        *status = GB_JSON_DECODER_STATUS_INVALID;
    }

    if (decoder == NULL || string == NULL)
    {
        return NULL;
    }

    GbBuffer_Clear(&decoder->input);
    if (GbBuffer_AppendString(&decoder->input, string) != GB_BASE_RET_OK)
    {
        if (status != NULL)
        {
            *status = GB_JSON_DECODER_STATUS_NO_MEMORY;
        }
        return NULL;
    }

    scan_status = json_decoder_scan((const char *)decoder->input.bytes,
                                    decoder->input.length,
                                    &consumed,
                                    true);
    if (status != NULL)
    {
        *status = scan_status;
    }

    if (scan_status != GB_JSON_DECODER_STATUS_OK)
    {
        return NULL;
    }

    return json_decoder_decode_document(decoder, consumed, status);
}

GbJsonObject *GbJsonDecoder_ParseBuffered(GbJsonDecoder *decoder, JsonDecoderStatus *status)
{
    size_t consumed = 0;
    JsonDecoderStatus scan_status = GB_JSON_DECODER_STATUS_INVALID;
    GbJsonObject *object = NULL;

    if (status != NULL)
    {
        *status = GB_JSON_DECODER_STATUS_INVALID;
    }

    if (decoder == NULL)
    {
        return NULL;
    }

    if (decoder->input.length == 0)
    {
        if (status != NULL)
        {
            *status = GB_JSON_DECODER_STATUS_INCOMPLETE;
        }
        return NULL;
    }

    scan_status = json_decoder_scan((const char *)decoder->input.bytes,
                                    decoder->input.length,
                                    &consumed,
                                    false);

    if (scan_status == GB_JSON_DECODER_STATUS_INCOMPLETE)
    {
        if (status != NULL)
        {
            *status = scan_status;
        }
        return NULL;
    }

    if (scan_status != GB_JSON_DECODER_STATUS_OK)
    {
        /* Drop the offending bytes so the next call starts clean. */
        GbBuffer_Clear(&decoder->input);
        if (status != NULL)
        {
            *status = scan_status;
        }
        return NULL;
    }

    object = json_decoder_decode_document(decoder, consumed, status);
    if (object != NULL)
    {
        size_t remaining = decoder->input.length - consumed;

        if (remaining > 0)
        {
            memmove(decoder->input.bytes, decoder->input.bytes + consumed, remaining);
        }

        decoder->input.length = remaining;
        decoder->input.bytes[remaining] = '\0';
    }
    else
    {
        GbBuffer_Clear(&decoder->input);
    }

    return object;
}

GbJsonObject *GbJsonDecoder_ParseBuffer(GbJsonDecoder *decoder,
                                    GbCycleBuffer *buffer,
                                    JsonDecoderStatus *status)
{
    uint8_t chunk[256];

    if (status != NULL)
    {
        *status = GB_JSON_DECODER_STATUS_INVALID;
    }

    if (decoder == NULL || buffer == NULL)
    {
        return NULL;
    }

    while (GbCycleBuffer_GetLength(buffer) > 0)
    {
        size_t count = GbCycleBuffer_Read(buffer, chunk, sizeof(chunk));

        if (count == 0)
        {
            break;
        }

        if (GbJsonDecoder_Feed(decoder, chunk, count) != GB_BASE_RET_OK)
        {
            if (status != NULL)
            {
                *status = GB_JSON_DECODER_STATUS_NO_MEMORY;
            }
            return NULL;
        }
    }

    return GbJsonDecoder_ParseBuffered(decoder, status);
}
