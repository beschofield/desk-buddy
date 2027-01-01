# Start here

Where the project stands on 2026-12-31, and what to do next.

**Next step: measure the real board and the flat cable, then change the Little tulip case to fit. Don't print any case file yet, test fits included.** They still have the path for a different cable.

## Where things stand

| Part | Status |
| --- | --- |
| Characters | Done. 35, all named. 21 are awake to begin with |
| Firmware | Runs on the real board at about 43 pictures a second |
| Choosing page | [Live](https://beschofield.github.io/desk-buddy/), and tried with the real buddy: choosing, renaming, and still there after unplugging |
| Power | Decided: USB only, no battery |
| Case | Little tulip and Slim Ripple chosen and fully designed once. Nothing printed. Neither fits the chosen cable |

## Next, in order

1. **Measure.** Fill in the blanks in [case/MEASUREMENTS.md](case/MEASUREMENTS.md#to-measure).
2. **Check which side the USB socket is on** when the picture is upright. The cable should leave towards the left, seen from the front. `UPSIDE_DOWN` in `board/main/board_esp.cpp` turns the picture over.
3. **Change Little tulip** for the real sizes and the flat cable. The planned changes are in [case/models-3d/README.md](case/models-3d/README.md), under "Cable chosen". Simulate tapping and swiping again, then remake its 3MF, test fit, pictures and steps.
4. **Print the Little tulip test fit**, try it with the board and cable, and fix what doesn't fit.
5. **Print the real Little tulip**, after going through the print settings in the same file.
6. **Do the same for Slim Ripple**, then pick a favorite. There is one board, so it has to move easily between them.

If the cable isn't here yet, the board sizes are enough for a small test piece for just the board, screws and buttons.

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

Measuring and changing the case needs none of the firmware tools. `tests/run.sh` and `board/install.sh` are for Mac and Linux. On Windows, follow [board/README.md](board/README.md) by hand.

If the board can't be reached, another program may be using its USB port. Close the choosing page and anything else that talks to USB devices.

## Online pages

Private. They open only for the account that made them.

- Case models, which are the working copies: [Little tulip](https://claude.ai/artifact/E6GJDZUK1yjPWAdXUsygPe) and [Slim Ripple](https://claude.ai/artifact/PSw845ggFoM7sZdf5Hfc75). If they can't be opened, rebuild them from each model's `source/` folder
- The earlier preview of the choosing page and the character lineup page are out of date. Use the live page and `index.html`

## Where to look

- [CLAUDE.md](CLAUDE.md): how to work on this
- [README.md](README.md): what everything is
- [case/README.md](case/README.md): case decisions
