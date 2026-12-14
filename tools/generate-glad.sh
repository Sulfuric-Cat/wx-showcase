#!/bin/sh
# Regenerates external/glad with glad2 (https://github.com/Dav1dde/glad).
#
#   tools/generate-glad.sh [api]        default api: gl:core=3.3
#
# Needs Python 3; glad2 is installed into a throw-away virtual environment.
set -eu

api="${1:-gl:core=3.3}"
root="$(cd "$(dirname "$0")/.." && pwd)"
venv="$(mktemp -d)"
trap 'rm -rf "$venv"' EXIT

python3 -m venv "$venv"
"$venv/bin/pip" install --quiet "glad2==2.0.8"

rm -rf "$root/external/glad"
# --loader  include the code that finds and opens the system GL library
# --mx      one GladGLContext struct per GL context instead of globals
"$venv/bin/glad" --api "$api" --extensions '' --reproducible \
    --out-path "$root/external/glad" c --loader --mx

echo "Generated $root/external/glad for $api"
