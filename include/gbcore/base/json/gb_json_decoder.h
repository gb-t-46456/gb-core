/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_DECODER_H
#define GB_BASE_JSON_DECODER_H

#include <gbcore/base/buffer/gb_buffer.h>
#include <gbcore/base/buffer/gb_cycle_buffer.h>
#include <gbcore/base/json/gb_json_object.h>

GB_BEGIN_DECLS

typedef enum
{
    GB_JSON_DECODER_STATUS_OK         = 0,
    GB_JSON_DECODER_STATUS_INCOMPLETE = 1,
    GB_JSON_DECODER_STATUS_INVALID    = 2,
    GB_JSON_DECODER_STATUS_NO_MEMORY  = 3
} JsonDecoderStatus;

/*
 * Incremental JSON object decoder.  Bytes fed through GbJsonDecoder_Feed()
 * (or read from a GbCycleBuffer) are accumulated until a complete top level
 * object is available; the object is then decoded and its bytes are
 * consumed, leaving any following document in the buffer.
 */
typedef struct
{
    GbBuffer input;
    bool constructed;
} GbJsonDecoder;

GB_BASE_API GbRet GbJsonDecoder_Construct(GbJsonDecoder *decoder);
GB_BASE_API void GbJsonDecoder_Dispose(GbJsonDecoder *decoder);
GB_BASE_API GbJsonDecoder *GbJsonDecoder_New(void);
GB_BASE_API void GbJsonDecoder_Delete(GbJsonDecoder *decoder);

/* Decode one complete document.  The decoder starts from a clean state. */
GB_BASE_API GbJsonObject *GbJsonDecoder_Parse(GbJsonDecoder *decoder,
                                           const char *string,
                                           JsonDecoderStatus *status);

GB_BASE_API GbRet GbJsonDecoder_Feed(GbJsonDecoder *decoder,
                                           const void *data,
                                           size_t length);

/* Decode the next complete document from the bytes fed so far.  On success
 * the consumed bytes are removed from the internal buffer.  Returns NULL
 * with status INCOMPLETE when more input is needed. */
GB_BASE_API GbJsonObject *GbJsonDecoder_ParseBuffered(GbJsonDecoder *decoder,
                                                   JsonDecoderStatus *status);

/* Consume every readable byte of buffer into the decoder, then decode the
 * next complete document. */
GB_BASE_API GbJsonObject *GbJsonDecoder_ParseBuffer(GbJsonDecoder *decoder,
                                                 GbCycleBuffer *buffer,
                                                 JsonDecoderStatus *status);

GB_END_DECLS

#endif /* GB_BASE_JSON_DECODER_H */
