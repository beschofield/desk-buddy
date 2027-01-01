# Board measurements

Waveshare ESP32-C6-Touch-LCD-1.47. All in mm. The sizes from the drawing haven't been checked against the real board yet.

## To measure

Use a caliper, in mm, with the board unplugged. "Expected" is from the table further down, or from the parts list.

| Board | Expected | Measured |
|---|---|---|
| Length | 44.50 | 44.48 |
| Width | 24.55 | 24.5 |
| Front of the glass to the tips of the screw posts | 10.60 | 10.7 |
| How far the USB socket sticks out past the edge | about 1 | 0.85 |
| USB end to the middle of BOOT and RESET | 7.75 | 7.75 |

| Flat cable | Measured |
|---|---|
| Metal plate: length, width, thickness | 4.84 (short, sits flush against the socket), 8.3, 2.4 |
| Flat strip: width, thickness | 5.65, 1.32 |
| Black block (silver metal on this cable): length, width, thickness | 12.02 across the socket, 6.44 front to back, 3.4 along the plug. Its big face sits flat against the board's end |
| Straight plug's grip: width, thickness | 12.15, 6.57 |
| Joiner, where the flat strip turns into the round cord: length, width, thickness | 19.69, 9.55, 7.08 |
| Flat strip length, black block to joiner | 52.38 |
| Cord thickness | 3.24 |
| Front of the glass to the back edge of the silver block, plugged in | 11.78: about 5.2 behind the back of the circuit board, and 1.1 past the tips of the screw posts. The block's front edge is then about 5.3 from the glass |
| Board plus plug, end to end, plugged in | 49.96 with the board at 44.46: the plug reaches 5.5 past the board's end. It doesn't push in flush, so the silver block sits about 2.1 from the board's end, not 0.85 |
| Board's end to the middle of the flat strip, plugged in | About 4.18 (hard to measure). The block's middle would be 3.8 |
| Which way the strip leaves, plugged into the board | At 90 degrees, from the block's back edge, straight out of the back of the board. Strip's 5.65 width runs across the socket |

| Other parts | Expected | Measured |
|---|---|---|
| Washers: width, hole, thickness | 60, 22, 4 | |
| Rubber feet: width, thickness | 8, 2.2, but may be 6, 2 | 6, 2, round |

## Little tulip test fit, printed 2026-12-31

- The board drops into the pocket level, with an even gap all round
- The pinhole lines up near the USB end
- The M2 × 5 screws reach the posts, but stop about 0.5 short of the tray floor: the posts' threads are only about 3.1 deep. The test fit's floor is 1.4 thick. The refitted case (2027-01-01) has 2.4 under the screw heads, which leaves about 2.6 of screw for the thread, so it should tighten fully. The first design had only 1.8, which would have left the same gap
- A pin through the pinholes clicks the buttons

## From the drawing

Sources:

- **D**: [Waveshare's dimension drawing](https://www.waveshare.com/w/upload/2/28/ESP32-C6-Touch-LCD-1.47-details-size.jpg), a printed number
- **C**: worked out from numbers in D
- **P**: estimated from the photos in D and in [the parts picture](https://www.waveshare.com/w/upload/7/71/ESP32-C6-Touch-LCD-1.47-details-inter.jpg). Not confirmed

"USB end" is the short end with the USB-C socket. Used sideways, it is on the left or right.

| What | Size | Source |
|---|---|---|
| Outline, long × short | 44.50 × 24.55 | D |
| Outline corner radius | 5.75 | D |
| Thickness, front to tips of screw posts | 10.60 | D |
| Front to back of circuit board | 6.60 | D |
| Black front part only | 5.40 | D |
| Circuit board | 1.20 | C |
| Screw posts stick out behind the circuit board | 4.00 | C |
| Screen glass | 42.00 × 22.05 | D |
| Visible screen | 32.93 × 17.75 | D |
| Visible screen to glass edge, short ends | 4.54 at the USB end, 4.53 at the other | D, C |
| Visible screen to glass edge, long sides | 2.15 | D |
| Screw posts | 4, M2 thread | D |
| Screw post spacing | 39.00 × 17.00 | D |
| Screw post centre to outline | 2.75 short ends, 3.77 long sides | D |
| BOOT and RESET centre from the USB end | 7.75 | C |
| BOOT and RESET, which edge | One on each long edge, pressed from the side | P |
| USB-C centre | Middle of the short end | P |
| USB-C socket sticks out past the outline | about 1 | P |
| USB-C height above the back of the circuit board | about 1.6 to its centre | P |
| Pin holes | 2 rows of 11, 17.78 apart, each row 25.40 long | D |
| Card slot | On the back, near the USB end. Which way the card goes in is not confirmed | P |
| Tallest part on the back besides the posts | The USB-C socket, about 3.2 | P |

Waveshare also offers a 2D/3D file, which has not been downloaded: https://files.waveshare.com/wiki/ESP32-C6-Touch-LCD-1.47/ESP32-C6-Touch-LCD-1.47-2D3D.zip

The -M version has pin headers already soldered on, which stick out much further at the back. These sizes are for the version without them.
