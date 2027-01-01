# Case

A 3D-printed case for the desk buddy. **Current designs: Little tulip and Slim Ripple.** Both have full first designs, but must be changed to fit the chosen cable. Print nothing yet. **To pick this up, start with [models-3d/README.md](models-3d/README.md).**

The direction is minimalist: a small object or sculpture first, a gadget second. That means slim, small and light on plastic, not plain. Keep a playful idea and a steady foot.

- [MEASUREMENTS.md](MEASUREMENTS.md): the board's sizes, and which ones still need checking on a real board
- `ideas-2d/`: every sketch and mockup. Open the `.html` files in a browser, or look at the `.png` with the same name
- [models-3d/](models-3d/README.md): next steps, print settings, and all six models with what their tap tests showed
- In `ideas-2d/`: `5-minimal` has 23 early sketches, mostly too simple and thick. `6-slim` has the 12 the current designs came from. `7-cables` shows how both cases change for the chosen cable
- `archive/`: the first four 3D ideas, not used

## Decisions so far

| Idea | Status |
|---|---|
| Little tulip, Slim Ripple | Chosen. Full first designs, Little tulip goes first. Waiting for the cable and board measurements |
| Orbit, Sprout | Outsides modelled only |
| Tulip | Outside modelled and saved. On hold |
| Gentle Ripple | Outside modelled and saved. On hold |
| See-through shell, three versions | Saved for later, see below |
| Slice | Dropped. The first version pointed at the ceiling, and neither upright version worked |
| Sunflower, Totem, Periscope, Sunburst, Gumdrop | Mocked up, not taken further |

**Style:** minimal, artistic, a little mid-century modern. The characters are the focus, so the case stays quiet: one plain shape with one good detail.

**Making it:** design for PLA on a Bambu P1S with an AMS, so several colours in one print are fine. PETG is also available, as are an H2D, X1E, X1C and a J750 resin printer.

## Tulip

Drawn in `ideas-2d/2-nine-mockups` (front, side and back). Sizes in mm, all first guesses.

- 78 wide, 52 deep, 96 tall
- Head: an oval, 78 × 56, about 24 thick, rounded at the back, leaning back 10 degrees. Its centre is 68 above the desk
- Front: a shallow oval bowl, 71 × 50, with the screen in the middle
- Stem: flares smoothly into a round foot 52 across. About 11 thick at its narrowest
- Cable: turns inside the head, goes down the stem and leaves low at the back of the foot
- Colours: sand and apricot, all cream, or olive and butter
- To solve: a USB-C plug probably won't fit through an 11 mm stem. Thicken it, or make it in halves or with an open channel. It is tall, so the foot needs weight

## Gentle Ripple

Drawn in `ideas-2d/3-second-round` (front and side) and `ideas-2d/2-nine-mockups` (back). Sizes in mm, all first guesses.

- 96 wide, 38 deep, 70 tall, leaning back 11 degrees
- Six rounded-rectangle rings around the screen. The smallest is 48.5 × 28.5 with 8.5 corners. Each one after that is 9.5 wider and 8.3 taller, with corners 5 larger
- **Each ring steps back 1.2, so 6 in total.** The earlier 18 was too much of a bump. The screen is the highest point, so nothing blocks a swipe
- About 22 thick at the screen and 16 at the outer ring, with a wedge-shaped foot behind
- Cable: turns inside and leaves low at the back of the foot
- Colours: pool, rose or oat, palest at the screen and deepest at the outer ring

The exact colour codes for both are in the `.html` files.

## What any case has to do

- Hold the board sideways, facing someone sitting at the desk, not the ceiling
- Keep the whole 42 × 22.05 glass clear, with a low rim, because swipes start at the screen's edges
- Let the cable leave towards the **left**, seen from the front. The board can go either way up: `UPSIDE_DOWN` in `board/main/board_esp.cpp` flips the picture. With it off, the socket was on the right, so it is now on. Not yet checked on the board
- Hide the cable. A straight plug would stick out 2 to 3 cm, so plan for an angled USB-C cable. The mockups allow about 12 beside the board at each end, which is an estimate until a cable is chosen
- Leave a way to press BOOT and RESET with a pin. They are on the long edges, 7.75 from the USB end
- Stay put when tapped and swiped, with grippy feet or weight, and cope with being picked up and shaken
- Let heat out
- Open again without breaking. The board has four M2 screw posts on the back, which suit a screwed-in holder
- No speaker and no battery
- Print without supports if possible

## Before printing a whole case

The board is here but not measured yet. Keep the key measurements easy to change, and print a small test-fit piece before a full print.

## Saved for later: see-through shell

In `ideas-2d/4-see-through`. All are 80 wide, 50 deep and 66 tall, inspired by the tinted clear electronics of the 1990s. Colours: teal, blue, purple and green. A solid screen surround, with a cream inner frame, steel weights, brass screws and a bright cable on show inside.

1. **Ribbed, P1S.** The ribs make the cloudiness look deliberate. The most forgiving.
2. **Smooth, P1S.** Flat front and back printed face-down on a smooth plate. Expect frosted glass.
3. **Smooth, J750.** Tinted clear resin with thin walls, then sanded and polished or lacquered. The closest to the real thing.

For clearer PETG: dry it first, print slow and hot in thin layers, with one wall, no top or bottom layers, and solid infill all in one direction. How cloudy each looks is a guess until some small test tiles are printed.
