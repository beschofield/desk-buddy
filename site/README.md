# Choose your buddies

A page for choosing who is awake, and what they are called. The buddy plugs into the computer by USB, and every change is saved on it straight away. Back on a wall plug, swiping sideways goes through everyone who is awake.

**Open it at https://beschofield.github.io/desk-buddy/**

It needs Chrome or Edge on a computer, and a USB cable that carries data. Safari, Firefox, phones and tablets may not be able to reach the buddy.

## Try it without a buddy

Build the [simulator](../simulator/README.md), open it, and press **Plug into a computer**. The page there talks to the real firmware.

## Make the page

    python site/build.py

On a Mac, type `python3`. The result is `site/out/index.html`, one file with everything in it.

To put a new version on the web:

    python site/publish.py

The page on the web doesn't change by itself, so do this after changing `page.html` or a character's drawing.

- `page.html` is the page. The buddies' drawings are added from the `index.html` at the top of the project.
- What the page and the buddy say to each other is listed in `firmware/cable.h`.

**It hasn't been tried with a real buddy yet**, only with the simulator and a stand-in for the USB port.
