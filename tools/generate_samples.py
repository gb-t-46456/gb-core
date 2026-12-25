#!/usr/bin/env python3
"""Generate device C code for the sample JSON models.

For every samples/<name>/model.json this script runs
`gb-device-generator --role=device --lang=c` and writes the generated
GbProduct tree into samples/<name>/gen/device/c.

The generated files are checked in so the build does not require Node.js,
gb-device-generator or Python. Re-run this script (or ./gen.sh / gen.bat)
after editing a model.json file.
"""

import argparse
import os
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SAMPLES_DIR = ROOT / "samples"


def find_generator(explicit):
    candidate = explicit or os.environ.get("GB_DEVICE_GENERATOR")
    if candidate:
        path = pathlib.Path(candidate).expanduser()
        if path.exists():
            if path.suffix in (".js", ".mjs", ".cjs"):
                return [shutil.which("node") or "node", str(path)]
            return [str(path)]
        found = shutil.which(candidate)
        if found:
            return [found]
        raise SystemExit("gb-device-generator not found: %s" % candidate)
    found = shutil.which("gb-device-generator")
    if found:
        return [found]
    sibling = ROOT.parent / "gb-device-generator" / "dist" / "cli.js"
    if sibling.is_file():
        node = shutil.which("node")
        if node:
            return [node, str(sibling)]
    raise SystemExit(
        "gb-device-generator not found; install it with 'npm install -g gb-device-generator' "
        "or pass --generator PATH / set GB_DEVICE_GENERATOR"
    )


def generate_sample(sample_dir, generator):
    name = sample_dir.name
    model_path = sample_dir / "model.json"
    gen_dir = sample_dir / "gen"

    if gen_dir.exists():
        shutil.rmtree(gen_dir)
    gen_dir.mkdir(parents=True)
    cmd = generator + [
        "--spec", str(model_path),
        "--role", "device",
        "--lang", "c",
        "--out", str(gen_dir),
    ]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        sys.stderr.write(result.stdout)
        sys.stderr.write(result.stderr)
        raise SystemExit("gb-device-generator failed for %s (exit %d)" % (name, result.returncode))
    print("generated %s -> %s" % (model_path.relative_to(ROOT), gen_dir.relative_to(ROOT)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generator", default=None,
                        help="path/command for gb-device-generator "
                             "(default: $GB_DEVICE_GENERATOR, PATH, or sibling repo)")
    parser.add_argument("--only", action="append", default=None,
                        help="only regenerate the named sample (repeatable)")
    args = parser.parse_args()

    generator = find_generator(args.generator)
    sample_dirs = []
    for child in sorted(SAMPLES_DIR.iterdir()):
        if child.is_dir() and (child / "model.json").is_file():
            if not args.only or child.name in args.only:
                sample_dirs.append(child)
    if not sample_dirs:
        raise SystemExit("no sample model.json files found under %s" % SAMPLES_DIR)
    for sample_dir in sample_dirs:
        generate_sample(sample_dir, generator)


if __name__ == "__main__":
    main()
