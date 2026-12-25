#!/usr/bin/env sh
# Regenerate samples/<name>/gen for every sample model using gb-device-generator.
# Usage: ./gen.sh [--only NAME]... [--generator PATH]
set -eu

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"

if command -v python3 >/dev/null 2>&1; then
    PYTHON=python3
elif command -v python >/dev/null 2>&1; then
    PYTHON=python
else
    echo "gen.sh: Python 3 is required to run gb-device-generator" >&2
    exit 1
fi

exec "$PYTHON" "$ROOT/tools/generate_samples.py" "$@"
