#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ -z "${DEVKITPRO:-}" ] && [ -d /opt/devkitpro ]; then
    export DEVKITPRO=/opt/devkitpro
fi
if [ -n "${DEVKITPRO:-}" ]; then
    export PATH="$DEVKITPRO/devkitARM/bin:$DEVKITPRO/tools/bin:$PATH"
fi
PYTHON=python3
if [ -x .venv/bin/python ]; then PYTHON=.venv/bin/python; fi
exec "$PYTHON" -B -u tools/builder.py "$@"
