#!/usr/bin/env bash
# Chạy test logic Mini BMS trên máy tính (không cần ESP32).
# Dùng: bash test/host/run_tests.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="${ROOT}/minibms/src"
INC="${ROOT}/minibms/include"
OUT="${ROOT}/test/host/build"
CC="${CC:-gcc}"

mkdir -p "${OUT}"

CFLAGS=(-std=c99 -O1 -g
        -Wall -Wextra -Werror -pedantic
        -Wconversion -Wsign-conversion -Wshadow -Wstrict-prototypes)

# AddressSanitizer + UBSan để bắt tràn mảng / tràn số có dấu (tắt bằng SAN=0)
if [ "${SAN:-1}" = "1" ]; then
    CFLAGS+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
fi

"${CC}" "${CFLAGS[@]}" \
    -I"${INC}" -I"${SRC}" \
    "${SRC}/protocol/protocol.c" \
    "${SRC}/diagnostics/diag.c" \
    "${SRC}/sensor/sensor_conv.c" \
    "${SRC}/monitoring/monitor_logic.c" \
    "${ROOT}/test/host/test_main.c" \
    -o "${OUT}/host_tests"

"${OUT}/host_tests"
