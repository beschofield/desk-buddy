#!/bin/bash
# Builds the firmware and puts it on the board, then shows the board's messages.
#   board/install.sh          build, install, and listen for 30 seconds
#   board/install.sh build    only build
#   board/install.sh files    build, and gather the three files for flashing from a browser
#                             (for a computer the board can't plug into). See board/README.md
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
if [ "$1" = files ]; then
  OUT="${DESK_BUDDY_FILES:-$HOME/desk-buddy-firmware}"; mkdir -p "$OUT"
  cp build/bootloader/bootloader.bin build/partition_table/partition-table.bin build/desk_buddy.bin "$OUT/"
  printf '%s\n' "Flash each file at its address. This keeps what the buddy saved, at 0x9000." \
    "0x0      bootloader.bin" "0x8000   partition-table.bin" "0x10000  desk_buddy.bin" > "$OUT/ADDRESSES.txt"
  echo "Files for flashing are in $OUT"; cat "$OUT/ADDRESSES.txt"; exit 0
fi
PORT="${PORT:-$(ls /dev/cu.usbmodem* /dev/ttyACM* 2>/dev/null | head -1)}"
[ -n "$PORT" ] || { echo "No board found. Use a cable that carries data, or hold BOOT while plugging it in."; exit 1; }
idf.py -p "$PORT" flash
python "$HERE/board/listen.py" "$PORT" 30 restart
