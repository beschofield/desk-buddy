# Simulator

Runs the real firmware code in a web browser, on a Mac or a PC. The code in `firmware/` is compiled as it is; only the hardware underneath is faked.

## Open it

Double-click `simulator.html` in Chrome or Edge. Everything is inside that one file.

- **Click** to tap, **hold** to press, **drag** to swipe. A touchscreen works too.
- **Shake it** jolts the motion sensor.
- **Plug into a computer** opens the page for choosing who is awake (`site/`), connected to this buddy.
- **Skip 4 hours** moves the clock ahead, to see a buddy get thirsty.
- **Unplug and replug** restarts the firmware and keeps what it saved.
- **Erase its memory** clears what it saved.
- **Load a firmware.wasm** adds another build to the list, so you can switch between versions.

The board is drawn at its real size, 44.5 mm wide, with the browser at 100% zoom. Browsers can't measure a screen, so an unfamiliar one may be a little off. To correct it, add the screen to `SCREENS` in `page.html`.

## Build it

Install [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) and Python 3, then run:

    python simulator/build.py          # once; results go in simulator/out
    python simulator/build.py --watch  # opens it, and reloads each time you save

On a Mac, type `python3`. GitHub also builds it on every push that touches the firmware: open the run under the repository's **Actions** tab and download `simulator-…` at the bottom.

## What is real and what is faked

`firmware/board.h` is the dividing line.

| Real firmware | Faked |
| --- | --- |
| Drawing, animation, moods | The screen: same 320 × 172 pixels and 16-bit colors |
| Working out taps, holds and swipes | Raw touch: is a finger down, and where |
| Deciding what counts as a shake | Motion readings |
| Deciding what to save | Flash storage, kept in the browser |
| Talking to the choosing page | The USB cable |

The faked screen takes as long to update as the real one should: about 11 ms for a full picture, using the 80 MHz clock from Waveshare's example code. The firmware gets 384 KB of memory in total, an estimate of what is left on the real chip.

## What it can't tell you

- **Processor speed.** The real chip is far slower than a computer, and has no hardware for decimal math. Smooth here does not mean smooth there.
- **Exact memory use.** 384 KB is an estimate.
- **The hardware itself:** wiring, chip drivers, true colors, viewing angle, and how the glass feels.

Check those on the real board.
