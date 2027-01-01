# Checks without a board

    tests/run.sh

Needs Python 3, Emscripten, Node and clang++, on a Mac or Linux. It takes a minute or two and ends with "Everything passed".

- `messages.mjs` talks to the real firmware the way the choosing page does: 33 checks, including nonsense, names that are too long, and unplugging.
- `pretend-chip/` runs the real board code against pretend chips. It checks every picture sent to the screen, touch, shaking and saving, with the picture both ways up and with no motion sensor.

Both expect the current names and the current list of who is awake, so changing those means changing the tests. Warnings about unused variables are harmless.

They can't check real speed, colors or wiring.
