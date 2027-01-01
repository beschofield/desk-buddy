# Start here

Where the project stands on 2026-12-31, and what to do next.

**Next step: flash the upside-down picture and check it, finish the last three measurements, then change the Little tulip case to fit the flat cable.** Don't print the real case yet.

## Where things stand

| Part | Status |
| --- | --- |
| Characters | Done. 35, all named. 21 are awake to begin with |
| Firmware | Runs on the real board at about 43 pictures a second. The picture is now turned over in the code (`UPSIDE_DOWN = true`) so the USB socket is on the left. Tests pass. **Not flashed or checked on the board yet** |
| Choosing page | [Live](https://beschofield.github.io/desk-buddy/), and tried with the real buddy: choosing, renaming, and still there after unplugging |
| Power | Decided: USB only, no battery |
| Measurements | Board and cable measured 2026-12-31: see [case/MEASUREMENTS.md](case/MEASUREMENTS.md). Three left, listed below |
| Case | Little tulip test fit printed and tried: the board pocket, screw holes and pinholes all fit. Its cable parts were for the old plug. The real cases still have the old cable path |

## Next, in order

1. **Flash and check the turned-over picture.** See [board/README.md](board/README.md). Check: the picture is upright with the socket on the left, a sideways swipe goes the right way, and a tap lands under the finger. If the socket is on the right after all, set `UPSIDE_DOWN` back to `false`.
2. **Finish measuring**, in [case/MEASUREMENTS.md](case/MEASUREMENTS.md#to-measure):
   - With the cable plugged in: the back of the circuit board to the back edge of the silver block, where the strip comes out. This places the slot
   - Rubber feet: width, thickness, round or square
   - Washers: width, hole, thickness, if they have arrived
3. **Change Little tulip** for the real sizes and the flat cable. The planned changes are in [case/models-3d/README.md](case/models-3d/README.md), under "Cable chosen". What the measurements changed:
   - The angled plug is much smaller than allowed for. Its silver block's big face, 12.02 × 6.44, sits flat against the end of the board: 12.02 across the socket, 6.44 from the screen towards the back. It sticks out only about 4.25 past the board's end (0.85 socket + 3.4 block)
   - The flat strip (5.65 × 1.32) leaves the block's back edge and goes straight back, perpendicular to the screen
   - The joiner, where the strip becomes the round cord, is 19.69 × 9.55 × 7.08 and sits 52.38 along the strip: behind or below the case, not inside it
   - The straight plug's grip is 12.15 × 6.57, just over the 12 the model allows for the slot and cord hook. Widen them
   - The posts are 0.1 taller than the drawing (10.7 glass to post tips)
   - Keep the board pocket (44.9 × 24.95), screw spacing and pinholes as they are: the test fit proved them
   Simulate tapping and swiping again, then remake the 3MF, test fit, pictures and steps.
4. **Print the new Little tulip test fit**, try it with the board and cable, and fix what doesn't fit.
5. **Print the real Little tulip**, after going through the print settings in [case/models-3d/README.md](case/models-3d/README.md).
6. **Do the same for Slim Ripple**, then pick a favorite. There is one board, so it has to move easily between them.

## Not checked on the real board

Nobody has reported a problem with these, but nobody has specifically checked them either:

- Noise or a missing strip at the picture's edges
- Colors against the simulator
- Swipe direction
- How hard a shake has to be
- Blank screen after a restart. It happened once. The wait after a restart was made longer, which is the likely fix but isn't proven

## Later, if wanted

- Add the hellos and affirmations to the firmware. The ones in `index.html` are samples
- Let the order of the buddies be changed on the choosing page
- Remove the old Picker tab from `index.html`
- Build the simulator on GitHub automatically. The file is ready in `simulator/github-build.yml.txt`: move it to `.github/workflows/simulator.yml`. Pushing it needs a GitHub sign-in with the `workflow` permission

## Setting up another computer

1. `git clone https://github.com/beschofield/desk-buddy.git`, then `git switch characters`
2. Set the commit name and no-reply email to match `git log -1`
3. Install only what you need:

| To do this | You need |
| --- | --- |
| Work on the case | A Claude account that can open the online models, and Bambu Studio to print |
| Change the page | Python 3 |
| Run the simulator and tests | Python 3, [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), Node and clang++ |
| Install on the board | [ESP-IDF 5.5.7](https://docs.espressif.com/projects/esp-idf/en/v5.5.7/esp32c6/get-started/index.html) and a USB-C cable that carries data |

Measuring and changing the case needs none of the firmware tools. `tests/run.sh` and `board/install.sh` are for Mac and Linux.

On Windows:

- **Install on the board:** use Espressif's ESP-IDF Windows installer, version 5.5.7. Then in its "ESP-IDF PowerShell", from `board\`, run `idf.py -p COM3 flash monitor`, with the board's own COM port from Device Manager. Follow [board/README.md](board/README.md). Keep the project in a folder with no spaces anywhere in its path, or the build fails. It builds straight from the project folder
- **Tests and simulator:** run them in WSL (Ubuntu), which needs the same tools as Linux: `sudo apt install clang nodejs rsync`, plus Emscripten in `~/emsdk`. `tests/run.sh` finds Emscripten there by itself
- **A computer the board can't plug into:** `board/install.sh files` builds for flashing from a browser. See [board/README.md](board/README.md)

If the board can't be reached, another program may be using its USB port. Close the choosing page and anything else that talks to USB devices.

## Online pages

Private. They open only for the account that made them.

- Case models, which are the working copies: [Little tulip](https://claude.ai/artifact/E6GJDZUK1yjPWAdXUsygPe) and [Slim Ripple](https://claude.ai/artifact/PSw845ggFoM7sZdf5Hfc75). If they can't be opened, rebuild them from each model's `source/` folder
- The earlier preview of the choosing page and the character lineup page are out of date. Use the live page and `index.html`

## Where to look

- [CLAUDE.md](CLAUDE.md): how to work on this
- [README.md](README.md): what everything is
- [case/README.md](case/README.md): case decisions
