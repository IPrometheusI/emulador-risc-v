#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

COMPAT_MAX_INSTRUCTIONS="${COMPAT_MAX_INSTRUCTIONS:-5000}"

run_case() {
    local game="$1"
    local log_file
    log_file="$(mktemp)"

    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
        ./build/salida --game "$game" --fps 0 --stats --max-instructions "$COMPAT_MAX_INSTRUCTIONS" \
        >"$log_file" 2>&1

    if ! rg -q "\\[stats-final\\]" "$log_file"; then
        echo "Compat regression failed for game '$game': missing [stats-final] output" >&2
        cat "$log_file" >&2
        rm -f "$log_file"
        exit 1
    fi

    rm -f "$log_file"
}

run_case "pong"
run_case "bomberman"

echo "compat-ok"
