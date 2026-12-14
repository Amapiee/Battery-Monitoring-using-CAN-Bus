#!/usr/bin/env bash
# Mô phỏng cả hệ thống bằng code firmware thật (cần gcc).
# Dùng: bash test/sim/run_sim.sh
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
S="${ROOT}/minibms/src"; OUT="${ROOT}/test/host/build"; mkdir -p "${OUT}"
gcc -O2 -std=c11 -Wall -I"${ROOT}/minibms/include" -I"${S}" \
  "${ROOT}/test/sim/sim_system.c" "${S}/protocol/protocol.c" "${S}/monitoring/monitor_logic.c" \
  "${S}/sensor/sensor_conv.c" "${S}/diagnostics/diag.c" -lm -o "${OUT}/sim_system"
"${OUT}/sim_system"
