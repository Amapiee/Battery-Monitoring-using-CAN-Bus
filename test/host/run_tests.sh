#!/usr/bin/env bash
# Bien dich va chay test logic tren may tinh (Linux/macOS/Git Bash). Can g++.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
FW="$ROOT/minibms"
OUT="$(mktemp -d)"
CXXFLAGS="-std=gnu++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion"
INC="-isystem $ROOT/test/host/stubs -I$FW/include"

# 1) Kiem tra cu phap ca 2 node voi canh bao muc cao
for node in NODE_SENSOR NODE_MONITOR; do
  for f in "$FW"/src/main.cpp "$FW"/src/*/*.cpp; do
    g++ $CXXFLAGS -Werror -D$node $INC -fsyntax-only "$f"
  done
done
echo "Bien dich cu phap 2 node: OK"

# 2) Chay test logic node giam sat
g++ -std=gnu++17 -DNODE_MONITOR $INC "$ROOT/test/host/test_monitoring.cpp" \
  "$FW"/src/monitoring/monitoring.cpp "$FW"/src/diagnostics/diagnostics.cpp "$FW"/src/protocol/protocol.cpp \
  "$FW"/src/can_bus/can_bus.cpp "$FW"/src/display/display.cpp "$FW"/src/alert/alert.cpp \
  "$FW"/src/watchdog/watchdog.cpp -o "$OUT/test_monitoring"
"$OUT/test_monitoring"
