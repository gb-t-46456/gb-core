/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef GB_BASE_JSON_H
#define GB_BASE_JSON_H

/*
 * Umbrella header for the JSON module.
 *
 *   GbJsonValue / GbJsonString / GbJsonNumber / GbJsonBoolean / GbJsonArray / GbJsonObject
 *       Object model with owned, reference-free payloads.
 *
 *   GbJsonTokenizer / GbJsonDecoder
 *       Strict RFC 8259 tokenizer and a decoder that can also consume
 *       documents incrementally from a stream.
 *
 *   GbJsonEncoder
 *       Compact or pretty printer.
 */

#include <gbcore/base/json/gb_json_definitions.h>
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/base/json/gb_json_string.h>
#include <gbcore/base/json/gb_json_number.h>
#include <gbcore/base/json/gb_json_boolean.h>
#include <gbcore/base/json/gb_json_array.h>
#include <gbcore/base/json/gb_json_object.h>
#include <gbcore/base/json/gb_json_token.h>
#include <gbcore/base/json/gb_json_tokenizer.h>
#include <gbcore/base/json/gb_json_decoder.h>
#include <gbcore/base/json/gb_json_encoder.h>

#endif /* GB_BASE_JSON_H */
