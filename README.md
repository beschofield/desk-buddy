# Desk buddy

**TL;DR: a tiny touchscreen friend that lives on your desk.** It bounces around its little screen, says hi when you tap it, falls asleep when you ignore it, and gets thirsty if you forget to water it. There are 35 to choose from, and they live in a small 3D-printed case.

<img src="art/hello.png" width="480" alt="A small oval desk toy on a round foot, with a purple octopus smiling on its screen">

*Still being made. The characters are drawn, and the first two cases are designed but not printed yet.*

## One buddy, six moods

Every buddy has the same six moods. Here is Octavia, who changes color with each one.

<img src="art/moods.png" width="480" alt="Octavia the octopus in six moods. Content: its everyday mood, bouncing around the screen. Surprised: tap it, and it pops up to say hello. Happy: after a hello, or a good drink of rain. Dizzy: you tapped it five times fast, or shook it. Sleepy: nobody has touched it for a while. Thirsty: every few hours, so press and hold to make it rain.">

## Meet all 35

### Animals

<img src="art/animals.png" width="480" alt="Fanny, Benedict, Amelia, Octavia, Jolene, Penelope, Elizabeth, Nadia, Timothy, Polly, Sally, Archie, Selma, Manny, Annabelle, Norman, Barbara and Angela">

### Plants

<img src="art/plants.png" width="480" alt="The Peabodys, Simon, Daphne, Kelsey, Audrey II, Rhonda, Cassidy, Becca, Peter and Mary Jane">

### Mashups and oddballs

<img src="art/oddballs.png" width="480" alt="Theodore, Tabitha, Dexter, Harriet, Angus, Libby and Casper">

## The cases

These two are being made first. Each is 7 to 8 cm wide, about 3 inches.

### Little tulip

<img src="art/little-tulip.png" width="480" alt="Little tulip: a shallow orange bowl around the screen, on a round peach foot">

### Slim Ripple

<img src="art/slim-ripple.png" width="480" alt="Slim Ripple: three thin green rings around the screen, held up by a curved leg behind">

### Other ideas

<img src="art/other-cases.png" width="480" alt="Orbit, with a yellow hoop. Sprout, standing on three leaves. Tulip, on a tall stem. Gentle Ripple, with six rings around the screen.">

More art: [case sketches](case/ideas-2d) and [characters that weren't picked](rounds/README.md).

---

# How it's built

| Folder or file | What it is |
| --- | --- |
| `index.html` | The character designs, as a browser preview |
| `firmware/` | The code for the board. All 35 buddies, without words so far |
| `firmware/lineup.h` | Who is awake to begin with |
| `board/` | Runs that firmware on the real board. Not tried on one yet. See [its instructions](board/README.md) |
| `site/` | [A page for choosing who is awake](https://beschofield.github.io/desk-buddy/), with the buddy plugged into a computer. See [its instructions](site/README.md) |
| `names/` | What the buddies are called. [Rename them here](names/README.md), no code needed |
| `rounds/` | Every design from earlier rounds that wasn't picked. [See them all](rounds/README.md) |
| `case/` | The 3D-printed case. [Where it stands](case/README.md) |
| `art/` | The pictures above. Run `python3 art/build.py` to remake them after changing a character, a name or a case |
| `simulator/` | Runs that firmware in a browser. See [its instructions](simulator/README.md) |

## Try it

Open `index.html` in a browser. It is one file with nothing to install. It loads the Fredoka font from Google Fonts, and falls back to a system font offline.

- **Play** shows every character on its own little screen: the 35 favorites first, then everyone who wasn't picked, round by round. Press Hide favorites to skip to those.
- **All moods** shows each character's six moods side by side. Press Cut or Keep to try out a smaller lineup. Your choices stay in your browser.
- **Swipe** is one screen you can swipe through, like the real thing.
- **Picker** is an earlier idea for choosing buddies on the device itself. The firmware doesn't have it any more: `site/` replaced it.

## How it behaves

| You do this | The buddy does this |
| --- | --- |
| Nothing | Bounces around, and sometimes says an affirmation |
| Swipe sideways | Makes way for the next one who is awake |
| Tap | Gives a happy, surprised hello |
| Tap five times fast | Gets dizzy |
| Press and hold | Gets rained on, which fixes thirst |
| Ignore it for a while | Falls asleep |

The six moods are content, happy, surprised, dizzy, sleepy and thirsty.

The affirmations and hellos in the file are samples. Edits made on the page are saved only in that browser. To change the defaults, edit `SAMPLE` in `index.html`.

## Where the characters live

Everyone who wasn't picked, from the first sketch on, is on the Play tab of `index.html` and in [earlier rounds](rounds/README.md). They aren't in the firmware.

Each one is an entry in the `B` list in `index.html`, drawn with flat shapes on a 320 × 172 canvas.

## Planned hardware

- Waveshare ESP32-C6-Touch-LCD-1.47, used sideways (320 × 172)
- Powered over USB, no speaker
- A small 3D-printed case, [designed here](case/README.md)

## Still to do

- Add the hellos and affirmations to the firmware
- Try the firmware on the real board, using the checklist in `board/README.md`
- Try the choosing page with the real board, then give it an address on the web
- Fit the case to the real cable and board, then print it
