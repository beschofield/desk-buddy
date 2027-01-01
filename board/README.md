# Putting the buddy on the board

This folder is the part of the firmware that talks to the real chips on the Waveshare ESP32-C6-Touch-LCD-1.47. The buddies themselves are in `firmware/`, shared with the simulator.

**It runs on the real board.** Drawing a buddy takes 2 to 12 ms for most of them, and up to 26 for the tumbleweed. Sending the picture to the screen takes another 12. The pins and settings come from [Waveshare's examples](https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47).

## Install it

1. Install [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.5.7/esp32c6/get-started/index.html), Espressif's free toolkit, version 5.5.
   Keep it and this project in folders with no spaces anywhere in their paths, or the build fails.
2. Plug the board in with a USB-C cable that carries data, not only power.
3. In an ESP-IDF terminal, from this folder:

```
idf.py flash monitor
```

The first build takes a few minutes. When it finishes, the buddy starts and its messages appear in the terminal. Press Ctrl+] to stop watching.

If the board isn't found, hold its BOOT button while you plug it in, then try again.

On a Mac or Linux, `board/install.sh` does step 3 for you, and it doesn't mind spaces in this project's path.

## Build on one computer, flash from another

For when the board can't plug into the computer that builds, such as a virtual machine or a server.

1. On the building computer: `board/install.sh files`. It builds, and puts three files and `ADDRESSES.txt` in `~/desk-buddy-firmware`.
2. Copy that folder to a computer with Chrome or Edge, and plug the board into it.
3. Open [Espressif's esptool-js page](https://espressif.github.io/esptool-js/), press **Connect**, and pick the board.
4. Add all three files, each at its address:

| Address | File |
| --- | --- |
| 0x0 | `bootloader.bin` |
| 0x8000 | `partition-table.bin` |
| 0x10000 | `desk_buddy.bin` |

5. Press **Program**. Don't press **Erase Flash**, and don't merge the files into one: both wipe what the buddy saved, which sits at 0x9000.
6. Press **Disconnect** or close the page, then unplug the board and plug it back in. The board often stays in flashing mode until it loses power, even when the page says it reset it, so a screen that doesn't respond after flashing usually just needs this.

If Connect can't find the board, hold BOOT while you plug it in. Close the choosing page first, because only one program can use the cable.

## Check on the first day

| Check | If it's wrong |
| --- | --- |
| The picture is the right way up, with the USB socket on the side you want | Change `UPSIDE_DOWN` in `main/board_esp.cpp`. Touch turns with it |
| No strip of noise or missing edge | Change `MARGIN` in the same file |
| Colors match the simulator | Expect them a little paler. Someone else with this board had to deepen theirs |
| Swiping left brings the next buddy in from the right | Look at `findFinger` in the same file |
| A shake makes it dizzy, and picking it up doesn't | Change the `g > 2` in `firmware/app.cpp` |
| It moves smoothly | Every 10 seconds the terminal shows pictures a second. Under about 25, the drawing needs to get faster |
| The choosing page connects and changes who is awake. Stop `idf.py monitor` first, because only one program can use the cable | Look at `readCable` in `main/board_esp.cpp` |
| It remembers the last buddy after unplugging | Look for "Nothing will be remembered" in the terminal |
