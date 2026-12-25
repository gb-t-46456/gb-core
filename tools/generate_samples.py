#!/usr/bin/env python3
"""Generate device code and GB model tables from the sample JSON models.

For every samples/<name>/model.json this script:
  1. derives a sanitized model definition compatible with xiot-codegen, and
     runs `xiot-codegen --role=device --lang=c` into samples/<name>/gen;
  2. generates samples/<name>/gen/gb_model.c/.h from the original GB model
     metadata (GB-native formats such as scaled16/bitmask16, access flags and
     bitmap value-lists), exposing gb_sample_model_<name>().

The generated files are checked in so the build does not require Python or
xiot-codegen. Re-run this script after editing a model.json file.
"""

import argparse
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
SAMPLES_DIR = ROOT / "samples"


def codegen_format(value, prop):
    """Map GB-native formats onto the closest format supported by xiot-codegen."""
    if value == "scaled16":
        vrange = prop.get("value-range")
        if isinstance(vrange, list) and len(vrange) >= 2 and vrange[0] >= 0 and vrange[1] <= 65535:
            return "uint16"
        return "int16"
    if value == "scaled32":
        vrange = prop.get("value-range")
        if isinstance(vrange, list) and len(vrange) >= 2 and vrange[0] >= 0 and vrange[1] <= 4294967295:
            return "uint32"
        return "int32"
    if value == "bitmask8":
        return "uint8"
    if value == "bitmask16":
        return "uint16"
    if value == "bitmask32":
        return "uint32"
    if value == "uint8_array":
        return "string"
    return value


def sanitize_for_codegen(model):
    """Produce a copy acceptable to xiot-codegen without altering model.json."""
    out = json.loads(json.dumps(model))

    def maybe_list(container, key):
        value = container.get(key)
        if not isinstance(value, list):
            return None
        return value

    for service in out.get("services", []):
        props = maybe_list(service, "properties")
        if props is not None:
            for prop in props:
                if not isinstance(prop, dict):
                    continue
                fmt = prop.get("format")
                if isinstance(fmt, str):
                    prop["format"] = codegen_format(fmt, prop)
                access = maybe_list(prop, "access")
                if access is not None:
                    # GB action-only properties use ["argument"]; xiot-codegen
                    # models them as non-readable/non-writable properties.
                    prop["access"] = [a for a in access if a != "argument"]
                values = maybe_list(prop, "value-list")
                if values is not None:
                    # xiot-codegen's value-list only accepts {"value": ...};
                    # bitmap entries use {"bit": N} and are kept only in gb_model.c.
                    filtered = [v for v in values if isinstance(v, dict) and "value" in v]
                    if filtered:
                        prop["value-list"] = filtered
                    else:
                        prop.pop("value-list", None)
        # xiot-codegen ignores the GB "arguments" extension; events in the
        # samples are argument-less.
        for event in maybe_list(service, "events") or []:
            if isinstance(event, dict):
                event.pop("arguments", None)
    return out


def c_string(text):
    """Return a C string literal for arbitrary text."""
    if text is None:
        return "NULL"
    data = str(text).encode("utf-8")
    pieces = ['"']
    for byte in data:
        if byte == 0x22:
            pieces.append('\\"')
        elif byte == 0x5C:
            pieces.append("\\\\")
        elif byte == 0x0A:
            pieces.append("\\n")
        elif byte == 0x0D:
            pieces.append("\\r")
        elif byte == 0x09:
            pieces.append("\\t")
        elif 0x20 <= byte <= 0x7E:
            pieces.append(chr(byte))
        else:
            pieces.append("\\%03o" % byte)
    pieces.append('"')
    return "".join(pieces)


FORMAT_MAP = {
    "bool": "GB_FORMAT_BOOL",
    "uint8": "GB_FORMAT_UINT8",
    "uint16": "GB_FORMAT_UINT16",
    "uint32": "GB_FORMAT_UINT32",
    "int8": "GB_FORMAT_INT8",
    "int16": "GB_FORMAT_INT16",
    "int32": "GB_FORMAT_INT32",
    "scaled16": "GB_FORMAT_SCALED16",
    "scaled32": "GB_FORMAT_SCALED32",
    "string": "GB_FORMAT_STRING",
    "bitmask8": "GB_FORMAT_BITMASK8",
    "bitmask16": "GB_FORMAT_BITMASK16",
    "uint8_array": "GB_FORMAT_UINT8_ARRAY",
}

ACCESS_MAP = {
    "read": "GB_ACCESS_READ",
    "write": "GB_ACCESS_WRITE",
    "notify": "GB_ACCESS_NOTIFY",
    "argument": "GB_ACCESS_ARGUMENT",
}

UNSIGNED_FORMATS = {"uint8", "uint16", "uint32", "bitmask8", "bitmask16"}
SIGNED_FORMATS = {"int8", "int16", "int32", "scaled16", "scaled32"}


def property_access(prop):
    terms = []
    for name in prop.get("access", []) or []:
        macro = ACCESS_MAP.get(name)
        if macro:
            terms.append(macro)
    return " | ".join(terms) if terms else "0"


def value_initializer(fmt, value):
    if isinstance(value, bool):
        return "GB_VALUE_BOOL", ".b = %s" % ("true" if value else "false")
    if isinstance(value, int):
        if fmt in SIGNED_FORMATS:
            return "GB_VALUE_SIGNED", ".i = %dLL" % value
        return "GB_VALUE_UNSIGNED", ".u = %dULL" % value
    if isinstance(value, float):
        return "GB_VALUE_DOUBLE", ".d = %r" % value
    return "GB_VALUE_STRING", None


def generate_model_c(model, sample_name):
    func = "gb_sample_model_" + sample_name
    lines = [
        "/* Auto-generated by tools/generate_samples.py from "
        "samples/%s/model.json. Do not edit. */" % sample_name,
        '#include "gb_model.h"',
        "",
        "#include <stddef.h>",
        "",
    ]

    services = model.get("services", []) or []

    # Static value lists, ranges and argument descriptors.
    for si, service in enumerate(services):
        siid = int(service.get("iid", 0))
        for pi, prop in enumerate(service.get("properties", []) or []):
            piid = int(prop.get("iid", 0))
            fmt = prop.get("format", "")
            prefix = "%s_s%d_p%d" % (sample_name, siid, piid)
            values = prop.get("value-list")
            if isinstance(values, list) and values:
                entries = []
                for vi, entry in enumerate(values):
                    if not isinstance(entry, dict):
                        continue
                    desc = c_string(entry.get("description", ""))
                    if "bit" in entry:
                        entries.append("    { NULL, %d, %s }" % (int(entry["bit"]), desc))
                    else:
                        vtype, init = value_initializer(fmt, entry.get("value"))
                        if init is None:
                            # Fall back to a string constant.
                            val_name = "%s_v%d" % (prefix, vi)
                            lines.append("static const gb_value %s = { GB_VALUE_STRING, { .bytes = { (uint8_t *)%s, %d } } };"
                                         % (val_name, c_string(str(entry.get("value", ""))),
                                            len(str(entry.get("value", "")).encode("utf-8"))))
                            entries.append("    { &%s, -1, %s }" % (val_name, desc))
                        else:
                            val_name = "%s_v%d" % (prefix, vi)
                            lines.append("static const gb_value %s = { %s, { %s } };"
                                         % (val_name, vtype, init))
                            entries.append("    { &%s, -1, %s }" % (val_name, desc))
                        continue
                if entries:
                    lines.append("static const gb_value_list_entry %s_vlist[] = {" % prefix)
                    lines.append(",\n".join(entries))
                    lines.append("};")
            vrange = prop.get("value-range")
            if isinstance(vrange, list) and vrange:
                nums = ", ".join("%dLL" % int(v) for v in vrange)
                lines.append("static const int64_t %s_range[] = { %s };" % (prefix, nums))
        for ai, action in enumerate(service.get("actions", []) or []):
            aid = int(action.get("iid", 0))
            prefix = "%s_s%d_a%d" % (sample_name, siid, aid)
            for direction in ("in", "out"):
                args = action.get(direction)
                if not isinstance(args, list) or not args:
                    continue
                entries = []
                for item in args:
                    if not isinstance(item, dict):
                        continue
                    urn = item.get("type")
                    if not urn and "piid" in item:
                        target = int(item["piid"])
                        for candidate in service.get("properties", []) or []:
                            if int(candidate.get("iid", 0)) == target:
                                urn = candidate.get("type")
                                break
                    entries.append("    { %s }" % c_string(urn or ""))
                if entries:
                    suffix = "in" if direction == "in" else "out"
                    lines.append("static const gb_argument_def %s_%s[] = {" % (prefix, suffix))
                    lines.append(",\n".join(entries))
                    lines.append("};")
        for ei, event in enumerate(service.get("events", []) or []):
            eiid = int(event.get("iid", 0))
            prefix = "%s_s%d_e%d" % (sample_name, siid, eiid)
            args = event.get("arguments")
            if isinstance(args, list) and args:
                entries = []
                for item in args:
                    if isinstance(item, int):
                        piid = item
                    elif isinstance(item, dict):
                        piid = int(item.get("piid", 0))
                    else:
                        continue
                    urn = ""
                    for candidate in service.get("properties", []) or []:
                        if int(candidate.get("iid", 0)) == piid:
                            urn = candidate.get("type", "")
                            break
                    entries.append("    { %s }" % c_string(urn))
                if entries:
                    lines.append("static const gb_argument_def %s_args[] = {" % prefix)
                    lines.append(",\n".join(entries))
                    lines.append("};")

    lines.append("")
    lines.append("const gb_model_def *%s(void)" % func)
    lines.append("{")

    service_expr = []
    for service in services:
        siid = int(service.get("iid", 0))
        props = service.get("properties", []) or []
        actions = service.get("actions", []) or []
        events = service.get("events", []) or []
        prop_array = "NULL"
        action_array = "NULL"
        event_array = "NULL"

        if props:
            entries = []
            for prop in props:
                piid = int(prop.get("iid", 0))
                fmt = prop.get("format", "")
                format_macro = FORMAT_MAP.get(fmt)
                if format_macro is None:
                    raise ValueError("unsupported GB format %r in sample %s" % (fmt, sample_name))
                prefix = "%s_s%d_p%d" % (sample_name, siid, piid)
                values = prop.get("value-list")
                if isinstance(values, list) and values:
                    vlist = "%s_vlist" % prefix
                    vlist_count = len(values)
                else:
                    vlist = "NULL"
                    vlist_count = 0
                vrange = prop.get("value-range")
                if isinstance(vrange, list) and vrange:
                    rng = "%s_range" % prefix
                    rng_count = len(vrange)
                else:
                    rng = "NULL"
                    rng_count = 0
                unit = c_string(prop["unit"]) if "unit" in prop and prop["unit"] is not None else "NULL"
                scale = prop.get("scale", 0.0)
                if scale is None:
                    scale = 0.0
                scale_text = repr(float(scale))
                max_length = int(prop.get("max-length", -1))
                entries.append(
                    "        { %d, %d, %s, %s, %s, %s, %s, %d, %s, %d, %s, %s, %d }"
                    % (piid, siid, c_string(prop.get("type", "")),
                       c_string(prop.get("description", "")), property_access(prop),
                       format_macro, vlist, vlist_count, rng, rng_count, unit,
                       scale_text, max_length))
            prop_array = "s%d_props" % siid
            lines.append("    static const gb_property_def %s[] = {" % prop_array)
            lines.append(",\n".join(entries))
            lines.append("    };")

        if actions:
            entries = []
            for action in actions:
                aid = int(action.get("iid", 0))
                prefix = "%s_s%d_a%d" % (sample_name, siid, aid)
                ins = action.get("in") or []
                outs = action.get("out") or []
                in_expr = "%s_in" % prefix if isinstance(ins, list) and ins else "NULL"
                out_expr = "%s_out" % prefix if isinstance(outs, list) and outs else "NULL"
                entries.append(
                    "        { %d, %d, %s, %s, %s, %d, %s, %d }"
                    % (aid, siid, c_string(action.get("type", "")),
                       c_string(action.get("description", "")), in_expr,
                       len(ins) if isinstance(ins, list) else 0,
                       out_expr, len(outs) if isinstance(outs, list) else 0))
            action_array = "s%d_actions" % siid
            lines.append("    static const gb_action_def %s[] = {" % action_array)
            lines.append(",\n".join(entries))
            lines.append("    };")

        if events:
            entries = []
            for event in events:
                eiid = int(event.get("iid", 0))
                prefix = "%s_s%d_e%d" % (sample_name, siid, eiid)
                args = event.get("arguments") or []
                args_expr = "%s_args" % prefix if isinstance(args, list) and args else "NULL"
                entries.append(
                    "        { %d, %d, %s, %s, %s, %d }"
                    % (eiid, siid, c_string(event.get("type", "")),
                       c_string(event.get("description", "")), args_expr,
                       len(args) if isinstance(args, list) else 0))
            event_array = "s%d_events" % siid
            lines.append("    static const gb_event_def %s[] = {" % event_array)
            lines.append(",\n".join(entries))
            lines.append("    };")

        service_expr.append(
            "        { %d, %s, %s, %s, %d, %s, %d, %s, %d }"
            % (siid, c_string(service.get("type", "")),
               c_string(service.get("description", "")), prop_array, len(props),
               action_array, len(actions), event_array, len(events)))

    lines.append("    static const gb_service_def services[] = {")
    lines.append(",\n".join(service_expr))
    lines.append("    };")
    lines.append("    static const gb_model_def model = { %s, %s, services, "
                 "sizeof(services) / sizeof(services[0]) };"
                 % (c_string(model.get("type", "")), c_string(model.get("description", ""))))
    lines.append("    return &model;")
    lines.append("}")
    lines.append("")
    return "\n".join(lines)


def generate_model_h(sample_name):
    func = "gb_sample_model_" + sample_name
    guard = "GB_SAMPLE_MODEL_%s_H" % sample_name.upper()
    return "\n".join([
        "/* Auto-generated by tools/generate_samples.py from "
        "samples/%s/model.json. Do not edit. */" % sample_name,
        "#ifndef %s" % guard,
        "#define %s" % guard,
        "",
        '#include "gbcore/gb_model.h"',
        "",
        "#ifdef __cplusplus",
        'extern "C" {',
        "#endif",
        "",
        "const gb_model_def *%s(void);" % func,
        "",
        "#ifdef __cplusplus",
        "}",
        "#endif",
        "",
        "#endif /* %s */" % guard,
        "",
    ])


def find_codegen(explicit):
    candidate = explicit or os.environ.get("XIOT_CODEGEN")
    if candidate:
        path = pathlib.Path(candidate).expanduser()
        if path.exists():
            return str(path)
        found = shutil.which(candidate)
        if found:
            return found
        raise SystemExit("xiot-codegen not found: %s" % candidate)
    found = shutil.which("xiot-codegen")
    if found:
        return found
    fallback = pathlib.Path.home() / ".local" / "bin" / "xiot-codegen"
    if fallback.exists():
        return str(fallback)
    raise SystemExit("xiot-codegen not found; pass --xiot-codegen PATH or set XIOT_CODEGEN")


def generate_sample(sample_dir, codegen):
    name = sample_dir.name
    model_path = sample_dir / "model.json"
    model = json.loads(model_path.read_text(encoding="utf-8"))
    sanitized = sanitize_for_codegen(model)
    gen_dir = sample_dir / "gen"

    with tempfile.NamedTemporaryFile("w", suffix=".json", encoding="utf-8", delete=False) as tmp:
        json.dump(sanitized, tmp, indent=2, ensure_ascii=False)
        tmp.write("\n")
        spec_path = tmp.name
    try:
        if gen_dir.exists():
            shutil.rmtree(gen_dir)
        gen_dir.mkdir(parents=True)
        cmd = [codegen, "--spec=" + spec_path, "--role=device", "--lang=c",
               "--out=" + str(gen_dir)]
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            sys.stderr.write(result.stdout)
            sys.stderr.write(result.stderr)
            raise SystemExit("xiot-codegen failed for %s (exit %d)" % (name, result.returncode))
    finally:
        try:
            os.unlink(spec_path)
        except OSError:
            pass

    (gen_dir / "gb_model.h").write_text(generate_model_h(name), encoding="utf-8")
    (gen_dir / "gb_model.c").write_text(generate_model_c(model, name), encoding="utf-8")
    # xiot-codegen emits `void invoke_x_y();` for no-argument actions, which is
    # not a prototype under strict C99. Normalize to `(void)` so handwritten
    # implementations can include the generated header with -Wstrict-prototypes.
    impl_header = gen_dir / "device" / "c" / "impl" / "product_impl.h"
    if impl_header.is_file():
        text = impl_header.read_text(encoding="utf-8")
        text = re.sub(r"\b(invoke_[A-Za-z0-9_]+)\(\);", r"\1(void);", text)
        impl_header.write_text(text, encoding="utf-8")
    print("generated %s -> %s" % (model_path.relative_to(ROOT), gen_dir.relative_to(ROOT)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xiot-codegen", default=None,
                        help="path to xiot-codegen (default: $XIOT_CODEGEN or PATH)")
    parser.add_argument("--only", action="append", default=None,
                        help="only regenerate the named sample (repeatable)")
    args = parser.parse_args()

    codegen = find_codegen(args.xiot_codegen)
    sample_dirs = []
    for child in sorted(SAMPLES_DIR.iterdir()):
        if child.is_dir() and (child / "model.json").is_file():
            if not args.only or child.name in args.only:
                sample_dirs.append(child)
    if not sample_dirs:
        raise SystemExit("no sample model.json files found under %s" % SAMPLES_DIR)
    for sample_dir in sample_dirs:
        generate_sample(sample_dir, codegen)


if __name__ == "__main__":
    main()
