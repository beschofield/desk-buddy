#!/usr/bin/env python3
"""Put the buddies' drawings into page.html, which makes one page that needs nothing else.

    python site/build.py    makes site/out/index.html

The drawings come from index.html at the top of the project, so they always match it.
"""
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE / "out" / "index.html"


def between(text, start, end):
    i = text.index(start)
    return text[i:text.index(end, i)]


def drawings():
    """The part of index.html that draws and moves a buddy, with only the ones the firmware has."""
    page = (HERE.parent / "index.html").read_text(encoding="utf-8")
    code = between(page, "const TAU=", "\nfunction pose(")
    code = code[:code.index("\n];", code.index("\nconst B=[")) + 3]
    code = code.replace(between(code, "const SAMPLE=", "const lines={}"), "")
    code = code.replace(between(code, "const read=", "const pick="), "")
    code = code.replace(between(code, "for(const id of['aff','hey'])", "const rgb="),
                        "lines.aff=[];lines.hey=['Oh, hey!','There you are!','Hi, you!'];\n")
    # the ones who weren't picked come last, each marked with its round
    code = code[:re.search(r"\n(//[^\n]*\n)*\{g:[1-9],", code).start()] + "\n];"
    moving = page[page.index("\nfunction pose("):]
    moving = moving[:moving.index("\n", moving.index("\nconst mk=") + 1)]
    return code + "\n".join(row for row in moving.split("\n") if not row.startswith(("function rain", "function dryUp")))


def page(simulator=False):
    text = (HERE / "page.html").read_text(encoding="utf-8").replace("/*ENGINE*/", drawings())
    return text.replace("/*SIMULATOR*/", "window.SIMULATOR=true" if simulator else "")


if __name__ == "__main__":
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(page(), encoding="utf-8")
    print(f"Built site/out/index.html ({OUT.stat().st_size // 1024} KB)")
