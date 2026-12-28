# Desk buddy

A tiny touchscreen desk toy. An animated character bounces around the screen, reacts when you touch it, and every so often stops to say something kind.

| Folder or file | What it is |
| --- | --- |
| `index.html` | The character designs, as a browser preview |
| `firmware/` | The code for the board. All 35 buddies, without words so far |
| `firmware/lineup.h` | Who is awake to begin with. You can also choose on the device: swipe down, then tap Edit |
| `board/` | Runs that firmware on the real board. Not tried on one yet. See [its instructions](board/README.md) |
| `names/` | What the buddies are called. [Rename them here](names/README.md), no code needed |
| `rounds/` | Every design from earlier rounds that wasn't picked. [See them all](rounds/README.md) |
| `simulator/` | Runs that firmware in a browser. See [its instructions](simulator/README.md) |

## Try it

Open `index.html` in a browser. It is one file with nothing to install. It loads the Fredoka font from Google Fonts, and falls back to a system font offline.

- **Play** shows every character on its own little screen: the 35 favorites first, then everyone who wasn't picked, round by round. Press Hide favorites to skip to those.
- **All moods** shows each character's six moods side by side. Press Cut or Keep to try out a smaller lineup. Your choices stay in your browser.
- **Swipe** is one screen you can swipe through, like the real thing.
- **Picker** shows how to choose buddies on the device. It has the same layout as the real one in `firmware/picker.cpp`.

## How it behaves

| You do this | The buddy does this |
| --- | --- |
| Nothing | Bounces around, and sometimes says an affirmation |
| Tap | Gives a happy, surprised hello |
| Tap five times fast | Gets dizzy |
| Press and hold | Gets rained on, which fixes thirst |
| Ignore it for a while | Falls asleep |

The six moods are content, happy, surprised, dizzy, sleepy and thirsty.

The affirmations and hellos in the file are samples. Edits made on the page are saved only in that browser. To change the defaults, edit `SAMPLE` in `index.html`.

## Characters

- **Plants:** Pea trio, Seedling, Dandelion, Cactus, Stinky, Mandrake, Tumbleweed, Kelp, Snapper, Radish
- **Animals:** Frog, Chick, Penguin, Axolotl, Puffer, Octopus, Jelly, Noodle, Moth, Roly-poly, Slowpoke, Urchin, Seal, Manatee, Stingray, Narwhal, Capybara, Lantern
- **Mashups and oddballs:** Teacup crab, Puddle, Pom-pom, Tubs, Walkies, Floatie, Just a face

Everyone who wasn't picked, from the first sketch on, is on the Play tab of `index.html` and in [earlier rounds](rounds/README.md). They aren't in the firmware.

Each one is an entry in the `B` list in `index.html`, drawn with flat shapes on a 320 × 172 canvas.

## Planned hardware

- Waveshare ESP32-C6-Touch-LCD-1.47, used sideways (320 × 172)
- Powered over USB, no speaker
- A small 3D-printed case

## Still to do

- Decide how to switch between characters
- Add the hellos and affirmations to the firmware
- Try the firmware on the real board, using the checklist in `board/README.md`
- Try the picker on the real screen: are the tiles big enough for a finger, and does it move smoothly?
- Design the case
