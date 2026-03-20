#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

PERF_INSTRUCTIONS="${PERF_INSTRUCTIONS:-15000}"
PERF_MIN_IPS="${PERF_MIN_IPS:-10000}"

set +e
time_output="$(
    {
        /usr/bin/time -p env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
            ./build/salida --game pong --fps 0 --max-instructions "$PERF_INSTRUCTIONS" >/dev/null
    } 2>&1
)"
run_status=$?
set -e

if [[ "$run_status" -ne 0 ]]; then
    echo "Perf regression failed: corrida del emulador termino con codigo $run_status" >&2
    echo "$time_output" >&2
    exit 1
fi

real_seconds="$(printf '%s\n' "$time_output" | awk '/^real / { print $2 }')"
if [[ -z "${real_seconds:-}" ]]; then
    echo "Perf regression failed: no se pudo medir tiempo real" >&2
    echo "$time_output" >&2
    exit 1
fi

ips="$(awk -v instructions="$PERF_INSTRUCTIONS" -v seconds="$real_seconds" 'BEGIN { if (seconds <= 0) seconds = 0.000001; printf "%.2f", instructions / seconds }')"
is_slow="$(awk -v ips="$ips" -v min_ips="$PERF_MIN_IPS" 'BEGIN { print (ips < min_ips) ? 1 : 0 }')"

if [[ "$is_slow" == "1" ]]; then
    echo "Perf regression: IPS=$ips por debajo del minimo $PERF_MIN_IPS" >&2
    exit 1
fi

echo "perf-ok ips=$ips min=$PERF_MIN_IPS"
