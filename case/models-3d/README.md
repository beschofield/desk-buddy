# 3D models

## Pick up here

Status on 2026-12-31: Little tulip and Slim Ripple are the two chosen cases, **Little tulip first**. Both will be printed, then one picked, as there is only one board. The board, cable and rubber feet are here, and measured in [MEASUREMENTS.md](../MEASUREMENTS.md). The Little tulip test fit was printed and the board fits it. **Don't print the real cases yet:** they still have the old cable path. [START-HERE.md](../../START-HERE.md) lists what the measurements change.

1. Measure the parts (mm), and fill them in under [To measure](../MEASUREMENTS.md#to-measure).
   - Cable: metal plate, strip and black block (length, width, thickness of each), the straight plug's grip (width, thickness), cord thickness, and a side photo of it plugged into the board.
   - Board: length, width, glass to post thickness, how far the USB socket sticks out, and how far BOOT and RESET are from the USB end.
   - Also check the washers and rubber feet against the parts list. The feet ordered may be 6 x 2, and the models assume 8 x 2.2.
2. Update the models for the cable, as described under "Cable chosen". **Little tulip is done (2027-01-01); Slim Ripple is not.** Recheck tapping and swiping, then remake the 3MFs, test fits, pictures and Build it steps. The online models are the working copies; `source/` is a copy of them.
3. Print the test fits, and fix anything that doesn't fit.
4. Print the real cases with the settings below.

### Print settings for the real cases

Starting points, not tested. For a 0.4 nozzle, with as few visible layer lines as possible and a matte finish. Go through these before the real cases are printed.

- Decided 2027-01-01: a whole-case draft first, in a test colour at 0.16 layers, to see it all together. Then the real case in its colours at 0.08. No separate finish test piece
- Bambu PLA Matte with its own preset, kept dry; textured PEI plate
- 0.08 layers (0.12 if too slow), first layer 0.2. Test fits can use 0.20.
- 3 walls, Arachne, outer wall about 60 mm/s or slower; 15% gyroid infill
- Seam aligned and painted onto the back
- Tree supports, kept off the front faces; ironing off
- Little tulip: paint a support blocker inside the plug hole in the back of the head, whose roof prints without help. Print the cap flat side down, no supports.
- Little tulip: the supports under the head's lower curve, above the saucer, were very hard to remove in the 0.16 draft. A wider neck would remove them but would block the lower reset pinhole, so the shape stays, and these settings make the supports easier to remove instead: support top Z distance 0.2 (the 0.08 preset sets it much closer), independent support layer height on, 2 top interface layers with 0.5 spacing, support-to-part XY gap 0.5. Twist supports off with pliers while holding the saucer, not the head
- Each piece on its own plate. Print a small front piece first to judge the finish.
- Slim Ripple inner rings: change filament at 4.1 high. Recheck this after the model changes.
- Tighten the screws gently
- Printed 2027-01-01 at 0.08: head, saucer and cap in Bambu PLA Basic (peach), bowl in Bambu PLA Matte (orange). Layer lines still show on the gentle curves (the stem's flare, the top of the head).
- Finishing, if wanted (not tried yet; practise on a draft first): wet-sand 220 or 320, then 400, 600, 800, up to 1500, with light pressure on a soft block so the curves stay round, and keep it cool (PLA softens around 60 C). Sand the whole visible surface evenly: sanded PLA Basic turns dull and slightly lighter next to its shine. Then a clear spray coat (gloss or satin), or plastic polish after 1500, brings back an even sheen. For the smoothest finish: sandable filler primer, sand, then paint. Don't sand the front rim, the bowl's recess, the board pocket, the plug hole and cap, the screw holes or the cord clip, or their fit changes.

## Tulip and Gentle Ripple: on hold

The first two, Tulip and Gentle Ripple, are outsides only and on hold. **Not ready to print:** they are solid inside, with only a plain pocket for the board. No holder, cable path, button holes, foot weight or vents yet.

| | Size, mm (wide, deep, tall) | Online, private |
|---|---|---|
| Tulip | 78 x 64 x 97 | [open](https://claude.ai/artifact/Uzx1vca416rAt9S84CJhip) |
| Gentle Ripple | 96 x 40 x 71 | [open](https://claude.ai/artifact/GRcSPWGGG6Y6W914DDiyHJ) |

Each folder has a `.step` file for any CAD program, a `.png` picture, and `source/`, the editable text behind the online model.

## Changed from the drawings

- Tulip: the stem is 16, not 11, so a USB-C plug should fit through. The foot is 64 across, not 52, to make room for weight. The cable leaves through an arch at desk level.
- Gentle Ripple: the foot also reaches forward under the rings, so it should not tip towards you.

## What we learned

Simulated short taps on the screen, with no cable. Estimates, not tested for real.

- Empty, both are too light. A 50 g tap knocks Tulip over and slides Gentle Ripple about 4 cm.
- With about 90 g in the foot and rubber feet, both stay up after a 100 g tap. Tulip rocks back about 27 degrees first. A 200 g tap tips both.
- A tall case needs a wide or heavy foot. This applies to any new idea too.
- Gentle Ripple looks 1 to 2 too shallow beside the USB socket for an angled plug.
- Its six shades need six filaments, and one AMS holds four.

## Little tulip and Slim Ripple: first full designs

Updated 2026-12-28. These have the insides too: weight, feet, board holder, cable path, button pinholes and vents. **Nothing has been printed, and the board, plug and button sizes are not confirmed.** Once the models fit the chosen cable, print the small test fit first (about 5 g), and have someone qualified check the design before it is used.

| | Size, mm (wide, deep, tall) | Plastic, before supports | Total | Online, private |
|---|---|---|---|---|
| Little tulip | 70 x 68 x 60 | 32 g | 201 g | [open](https://claude.ai/artifact/E6GJDZUK1yjPWAdXUsygPe) |
| Slim Ripple | 78 x 71 x 46 | 33 g | 202 g | [open](https://claude.ai/artifact/PSw845ggFoM7sZdf5Hfc75) |

Each folder has the case (`.3mf`), its test fit (`-test-fit.3mf`), pictures and `source/`. `little-tulip/characters/` shows each buddy at its real size in the 78 wide version. The steps are in the Build it tab online. The 3MFs hold one colour, so set the others in the slicer.

Parts for one case:

- 2 M20 large washers (DIN 9021 / ISO 7093): 60 across, 22 hole, 4 thick, about 77 g each
- 6 stick-on rubber feet, 8 x 2.2
- 4 M2 x 5 pan head screws
- DbillionDa flat 90 degree USB-C to USB-C cable, 6 ft (see below)
- Epoxy or thin double-sided tape

**Cable chosen 2026-12-28: DbillionDa flat 90 degree USB-C to USB-C, 6 ft.** Its thin strip leaves from the plug's wide side, so it must go straight out of the back instead of down beside the board. Measured 2026-12-31 (see [MEASUREMENTS.md](../MEASUREMENTS.md)).

**Little tulip now fits it (2027-01-01). Slim Ripple doesn't yet, so don't print Slim Ripple or its test fit.** What changed in Little tulip:

- The head is 70 wide, not 78, and the bowl opening 64, keeping the same rim. The owner chose 70.
- The big plug pocket beside the board became a small one for the silver block: 5.5 past the board's left end, 12.02 across, down to 11.78 behind the glass, with 0.4 of room all round. The first refit allowed only 4.25; the printed test fit showed the plug doesn't push in flush and reaches 5.5 (board and plug together 49.96).
- The whole angled plug passes through a hole in the back of the head, on the plug side, shaped like the plug end-on: a 3.8 x 12.8 part for the silver block and a 7 x 8.7 part reaching in for its metal tip. Push the plug forward through it from behind, plug it into the board in front of the head, then push the board into its pocket: the strip slides back out through the hole. A small press-in cap (`cap.part`, about 0.3 g, the head's colour) fills the hole round the strip, with a slot open at the bottom for it, and its outer face follows the head's curve. Nothing shows from the front.
- Changed 2027-01-01 after the 0.16 draft: before that the strip went through a 2.2 slit that started behind the plug pocket. A flat strip can only bend across its width, not up or down, so it couldn't reach that slit while the plug block was still in front of the head. A slit right through to the front would have worked but left a notch in the front rim, so the owner chose the hole and cap. The test fit still has the old slit, which was fine in its thin floor.
- The cap has 0.25 of gap all round (`gap` in `cap.part`). The test reprint's hole came out about 0.2 under the drawing (12.62 and 8.48 tall), and a cap with 0.1 of gap was too big; the new one isn't printed yet. The hole's roof prints rough without supports, but the cap hides it. The side of its slot nearest the edge is a thin leg, about 1.9 wide, so press it in gently. A dab of glue holds it if it is loose.
- A small clip on the back of the saucer's rim holds the round cord, pressed in from behind. It hangs on the saucer's solid outer wall, not on the thin roof over the washers. It starts on the print bed, and a notch under it lets the cord turn back along the desk, because the saucer stands only 1.6 above the desk on its feet. The cord squeezes about 0.3 through the clip's 2.9 mouth: the clip doesn't flex, so it is a firm press, not a click. If it is too tight once printed, widen the mouth (`cable_d - 0.4 mm` in the slot) a little
- The strip isn't modeled. Worked out on paper: from the back of the head it needs about 32 of its 52 to reach the saucer, so about 20 spare makes a gentle loop behind the head. The joiner should then lie on the saucer behind the head, left of the stem, with the round cord leaving it near the clip
- The pocket is 0.1 deeper for the 10.7 posts, and the plastic under the board's screw heads is now 2.4 thick (it was 1.8), so a 5 mm screw stops before the posts' 3.1 of thread runs out.
- Feet are 6 x 2, as bought.
- The stem's flare onto the saucer is one smooth curve (2027-01-01, after the test reprint): it leaves the saucer flat and meets the stem straight up. It used to meet the saucer at an angle and bend at two points, which printed as a flat band and then a step. Same size and shape otherwise.
- The test fit has the new plug pocket and the old slit, and a 4 thick floor with the screw heads sunk flush, leaving the same 2.4 under them as the case.

Simulated, no cable, friction guessed at 0.6. Estimates, not tested for real:

- Little tulip, 70 wide (2027-01-01, before the plug hole and cap, which change its weight by well under a gram): a 100 g tap in the middle doesn't move it, and neither does a 50 g sideways swipe. A 300 g tap or swipe knocks it over. An upward swipe holds up to 70 g while pressing at 70 g; at 100 g and 100 g it tips over, as before. Pressing hard into the screen is what tips it: 100 g upward while pressing at 50 g only rocks it 2 degrees. Thinnest wall 1.06 (the roof over the washers), the test fit's 1.2.
- Before the refit (2026-12-28): a 100 g tap in the middle: both stay put. A 100 g sideways swipe, pressing at 50 g: Little tulip slides 8 mm, Slim Ripple 69 mm. A 100 g upward swipe, pressing at 100 g: both tip over. Both hold at 50 g

## Orbit and Sprout: outsides only

Not ready to print, and too light: a 100 g tap slides them 5 to 16 cm.

| | Size, mm (wide, deep, tall) | Plastic | Online, private |
|---|---|---|---|
| Orbit | 75 x 48 x 60 | 20 g | [open](https://claude.ai/artifact/5RaMDUnZMTvHDNUtjwQBFJ) |
| Sprout | 84 x 68 x 53 | 22 g | [open](https://claude.ai/artifact/Rv23iZV79WUtf5LoiCCPyA) |
