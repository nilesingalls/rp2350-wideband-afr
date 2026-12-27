#!/usr/bin/env bash
set -euo pipefail
repo="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:?Usage: bash scripts/generate-badge-frames.sh /path/to/badge_frames.h}"
source="$repo/tools/render_badges.c"
if [[ -s "$out" && "$out" -nt "$source" ]]; then
    echo "Using cached chrome badge frames: $out"
    exit 0
fi
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
"${HOST_CC:-cc}" -std=c11 -O3 -pthread "$source" -lm -o "$tmp/render_badges"
"$tmp/render_badges" "$tmp/badge_frames.h"
# Do not leave a partial header if the renderer is interrupted.
cp "$tmp/badge_frames.h" "$out.tmp"
mv "$out.tmp" "$out"
