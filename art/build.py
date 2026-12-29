#!/usr/bin/env python3
"""Remake the pictures in the front page README. Needs Google Chrome.

    python3 art/build.py            all of them
    python3 art/build.py moods      just one

The characters come from index.html, their names from names/names.txt and the
cases from the pictures in case/models-3d, so run this after changing any of those.
"""
import base64, json, re, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
WIDTH = 360  # about as wide as a phone shows it, so text sizes here are what people see
SHEETS = ["hello", "moods", "plants", "animals", "oddballs", "little-tulip", "slim-ripple", "other-cases"]
CASES = ["little-tulip", "slim-ripple", "orbit", "sprout", "tulip", "gentle-ripple"]

sys.path.insert(0, str(ROOT / "names"))
from names import read


def page(sheet):
    html = (ROOT / "index.html").read_text()
    buddies = re.findall(r"\{g:0,n:'([^']+)'", html)
    found = read((ROOT / "names/names.txt").read_text(), buddies)
    names = found[0] if isinstance(found, tuple) else found
    data = {"sheet": sheet, "names": names, "cases": {
        c: "data:image/png;base64," + base64.b64encode((ROOT / f"case/models-3d/{c}/{c}.png").read_bytes()).decode()
        for c in CASES}}
    extra = (HERE / "sheets.html").read_text().replace("/*DATA*/null", json.dumps(data))
    # index.html keeps its drawing code inside one block, so the sheet's code goes in at the end of that block
    style, code = extra.split("<script>")
    head, end, tail = html.rpartition("}\n</script>")
    if not end:
        sys.exit("index.html has changed shape: its script should end with } on a line of its own")
    return head + ";\n" + code.split("</script>")[0] + end + tail + style


def shoot(sheet):
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp) / "page.html"
        src.write_text(page(sheet))
        base = [CHROME, "--headless=new", "--disable-gpu", "--hide-scrollbars", f"--user-data-dir={tmp}/profile",
                "--virtual-time-budget=8000", "--force-device-scale-factor=3", "--default-background-color=00000000"]
        dom = subprocess.run(base + [f"--window-size=600,900", "--dump-dom", src.as_uri()],
                             capture_output=True, text=True, timeout=90).stdout
        tall = re.search(r'data-tall="(\d+)"', dom)
        if not tall:
            why = re.search(r'data-err="([^"]*)"', dom)
            sys.exit(f"{sheet}: the page didn't finish drawing. {why[1] if why else ''}")
        out = HERE / f"{sheet}.png"
        subprocess.run(base + [f"--window-size={WIDTH},{tall[1]}", f"--screenshot={out}", src.as_uri()],
                       capture_output=True, timeout=90, check=True)
        print(out.relative_to(ROOT), out.stat().st_size // 1024, "KB")


for s in sys.argv[1:] or SHEETS:
    shoot(s)
