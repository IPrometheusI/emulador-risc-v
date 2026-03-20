#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

RISCV_TESTS_DIR="${RISCV_TESTS_DIR:-/tmp/riscv-tests}"
RISCV_TEST_PATTERN="${RISCV_TEST_PATTERN:-rv32ui-p-*}"
RISCV_MAX_INSTRUCTIONS="${RISCV_MAX_INSTRUCTIONS:-3000000}"

if [[ ! -x "./build/salida" ]]; then
    echo "No existe ./build/salida. Ejecuta 'make Build' primero." >&2
    exit 1
fi

if [[ ! -d "$RISCV_TESTS_DIR/isa" ]]; then
    echo "No se encuentra '$RISCV_TESTS_DIR/isa'." >&2
    echo "Configura RISCV_TESTS_DIR con la ruta local de riscv-tests." >&2
    exit 1
fi

shopt -s nullglob
tests=( "$RISCV_TESTS_DIR"/isa/$RISCV_TEST_PATTERN )
shopt -u nullglob

if [[ ${#tests[@]} -eq 0 ]]; then
    echo "No se encontraron tests con patron '$RISCV_TEST_PATTERN' en '$RISCV_TESTS_DIR/isa'." >&2
    exit 1
fi

pass_count=0
fail_count=0
declare -a failed_tests=()

for test_path in "${tests[@]}"; do
    test_name="$(basename "$test_path")"
    log_file="$(mktemp)"

    set +e
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
        ./build/salida --elf "$test_path" --riscv-tests --max-instructions "$RISCV_MAX_INSTRUCTIONS" \
        >"$log_file" 2>&1
    run_code=$?
    set -e

    if [[ "$run_code" -eq 0 ]] && rg -q "\\[riscv-test\\] ecall-exit .*result=PASS" "$log_file"; then
        printf "PASS %-24s code=%d\n" "$test_name" "$run_code"
        pass_count=$((pass_count + 1))
    else
        printf "FAIL %-24s code=%d\n" "$test_name" "$run_code"
        fail_count=$((fail_count + 1))
        failed_tests+=( "$test_name" )
    fi

    rm -f "$log_file"
done

echo "riscv-conformance summary: total=${#tests[@]} pass=$pass_count fail=$fail_count"

if [[ "$fail_count" -gt 0 ]]; then
    echo "failed-tests: ${failed_tests[*]}"
    exit 1
fi

echo "riscv-conformance ok"
