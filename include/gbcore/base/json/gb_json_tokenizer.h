/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_TOKENIZER_H
#define GB_BASE_JSON_TOKENIZER_H

#include <gbcore/base/json/gb_json_token.h>
#include <gbcore/base/container/gb_queue.h>

GB_BEGIN_DECLS

typedef struct
{
    GbQueue queue; /* GbJsonToken* */
    const char *string;
    size_t length;
} GbJsonTokenizer;

GB_BASE_API GbRet GbJsonTokenizer_Construct(GbJsonTokenizer *tokenizer);
GB_BASE_API void GbJsonTokenizer_Dispose(GbJsonTokenizer *tokenizer);

/* Tokenize the complete document held in string/length.  The tokenizer
 * validates token level syntax, not the object/array structure. */
GB_BASE_API GbRet GbJsonTokenizer_Parse(GbJsonTokenizer *tokenizer,
                                              const char *string,
                                              size_t length);

GB_BASE_API GbJsonToken *GbJsonTokenizer_Head(const GbJsonTokenizer *tokenizer);
GB_BASE_API void GbJsonTokenizer_Pop(GbJsonTokenizer *tokenizer);
GB_BASE_API uint32_t GbJsonTokenizer_GetSize(const GbJsonTokenizer *tokenizer);

GB_END_DECLS

#endif /* GB_BASE_JSON_TOKENIZER_H */
