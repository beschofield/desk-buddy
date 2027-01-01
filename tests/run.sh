#!/bin/bash
# Checks the firmware without a board. Needs Emscripten, Node and clang++.
# 1. messages.mjs: talks to the real firmware as the choosing page does
# 2. pretend-chip: runs board/main/board_esp.cpp against pretend chips, both ways up, and with no motion sensor
set -e
cd "$(dirname "$0")/.."
command -v em++ > /dev/null || . "${EMSDK:-$HOME/emsdk}/emsdk_env.sh" > /dev/null 2>&1
python3 simulator/build.py
node tests/messages.mjs simulator/out/firmware.wasm

T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
P=tests/pretend-chip
C=(clang++ -std=c++20 -O1 -g -Wall -Wextra -Wno-missing-field-initializers -fsanitize=address,undefined -I$P/headers -Isimulator/out)
B=(-Dboard_draw=real_board_draw -Dread=fake_read -Dfputs=fake_puts -include $P/fakeio.h)
# Both settings are checked, whichever one the board uses
for v in normal:false flipped:true; do
  sed -E -e "s/UPSIDE_DOWN = (true|false)/UPSIDE_DOWN = ${v#*:}/" -e "s|\.\./\.\./firmware/|$PWD/firmware/|" board/main/board_esp.cpp > "$T/${v%:*}.cpp"
  grep -q "UPSIDE_DOWN = ${v#*:};" "$T/${v%:*}.cpp"
done
"${C[@]}" "${B[@]}" -c "$T/normal.cpp" -o "$T/normal.o"
"${C[@]}" "${B[@]}" -c "$T/flipped.cpp" -o "$T/flipped.o"
"${C[@]}" -c $P/fakeboard.cpp -o "$T/fakeboard.o"
for f in firmware/*.cpp; do "${C[@]}" -c "$f" -o "$T/fw_$(basename "$f" .cpp).o"; done
for v in normal flipped; do clang++ -fsanitize=address,undefined "$T/$v.o" "$T/fakeboard.o" "$T"/fw_*.o -o "$T/$v"; done
# A stuck program is stopped after 50 seconds
run() { echo "== $*"; perl -e 'alarm 50; exec @ARGV' "$T/$1" "${@:2}"; }
run normal; run flipped; run normal noimu
echo "Everything passed"
