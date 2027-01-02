# Start here

Where the project stands on 2027-01-01, and what to do next.

**Next step: print the real Little tulip in its colours at 0.08, with the support settings in [case/models-3d/README.md](case/models-3d/README.md). The test reprint proved the plug goes through the back and the board and plug seat; the cap was shrunk afterwards and isn't reprinted.**

## Where things stand

| Part | Status |
| --- | --- |
| Characters | Done. 35, all named. 21 are awake to begin with |
| Firmware | Runs on the real board at about 43 pictures a second. The picture is turned over (`UPSIDE_DOWN = true`) so the USB socket is on the left. Flashed and checked 2027-01-01: upright with the socket on the left, a sideways swipe brings in the next buddy, and a tap lands under the finger. Falls asleep after 10 minutes without a touch (`SLEEPY_AFTER` in `firmware/app.cpp`) |
| Choosing page | [Live](https://beschofield.github.io/desk-buddy/), and tried with the real buddy: choosing, renaming, and still there after unplugging |
| Power | Decided: USB only, no battery |
| Measurements | Board, cable and rubber feet measured 2026-12-31 and 2027-01-01: see [case/MEASUREMENTS.md](case/MEASUREMENTS.md). Only the washers are left, when they arrive |
| Case | Little tulip refitted for the flat cable on 2027-01-01: 70 wide, small plug pocket, a plug hole in the back with a small cap (since 2027-01-01, replacing the slit), cord clip. The test fit is printed and works; a whole 0.16 draft is printed. The first test fit proved the board pocket, screw holes and pinholes. Slim Ripple still has the old cable path |

## Next, in order

1. **Done 2027-01-01:** the turned-over picture is flashed and upright with the socket on the left. A tap lands on the buddy under the finger.
2. **Measuring: done 2027-01-01**, except the washers (width, hole, thickness), which haven't arrived. Fill them in [case/MEASUREMENTS.md](case/MEASUREMENTS.md#to-measure) when they do; the model assumes 60, 22 and 4.
3. **Change Little tulip** for the real sizes and the flat cable. **Done 2027-01-01**: 70 wide, a small pocket for the plug, a slit in the back for the flat strip (open at the bottom, so nothing is threaded), a cord clip on the saucer, 2.4 of plastic under the board's screw heads, and 6 x 2 feet. Details in [case/models-3d/README.md](case/models-3d/README.md), under "Cable chosen". The joiner's place and how the strip curves down were worked out on paper, not modeled.
4. **Done 2027-01-01:** the Little tulip test fit works with the board and cable: board pocket, screws, pinholes, plug pocket and slit. The second print needed a longer plug pocket, because the plug reaches 5.5 past the board.
5. **Done 2027-01-01:** a whole Little tulip draft at 0.16. The supports under the head were very hard to remove (slicer settings for the final are in [case/models-3d/README.md](case/models-3d/README.md)), and the flat strip couldn't get into its slit, so the slit became a plug hole in the back with a small cap.
6. **Done 2027-01-01:** reprinted the head and cap in the test colour. The new support settings came off much more easily, nothing grew in the plug hole, the plug goes through the back, and the board and plug push in and sit. The cap was too big, so it is now 0.3 smaller each way; it is quick to reprint if it still doesn't fit.
7. **Print the real Little tulip**, after going through the print settings in [case/models-3d/README.md](case/models-3d/README.md).
8. **Do the same for Slim Ripple**, then pick a favorite. There is one board, so it has to move easily between them.

## Not checked on the real board

Nobody has reported a problem with these, but nobody has specifically checked them either:

- Noise or a missing strip at the picture's edges
- Colors against the simulator
- Swipe direction: checked 2027-01-01 with the picture turned over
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
