#!/bin/bash
# Builds the firmware and puts it on the board, then shows the board's messages.
#   board/install.sh          build, install, and listen for 30 seconds
#   board/install.sh build    only build
# ESP-IDF fails on paths with spaces, so this builds in a copy: ~/.cache/desk-buddy
# Set IDF_PATH if ESP-IDF isn't in ~/esp/esp-idf-v5.5.7. Mac and Linux only.
set -e
cd "$(dirname "$0")/.."
W="${DESK_BUDDY_BUILD:-$HOME/.cache/desk-buddy}"; mkdir -p "$W"
HERE="$PWD"
rsync -a --delete firmware names "$W/"
rsync -a --delete --exclude build --exclude 'sdkconfig' --exclude 'sdkconfig.old' --exclude managed_components board "$W/"
. "${IDF_PATH:-$HOME/esp/esp-idf-v5.5.7}/export.sh" > /dev/null
cd "$W/board"
idf.py build
[ "$1" = build ] && exit 0
PORT="${PORT:-$(ls /dev/cu.usbmodem* /dev/ttyACM* 2>/dev/null | head -1)}"
[ -n "$PORT" ] || { echo "No board found. Use a cable that carries data, or hold BOOT while plugging it in."; exit 1; }
idf.py -p "$PORT" flash
python "$HERE/board/listen.py" "$PORT" 30 restart
