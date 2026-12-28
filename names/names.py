#!/usr/bin/env python3
"""Turn names.txt into a header for the firmware. The builds run this by themselves.

A name that can't be used gets a message and the buddy keeps its old one, so a typo never stops a build.
"""
import re, sys, unicodedata
from pathlib import Path

HERE = Path(__file__).resolve().parent
LONGEST = 16
LONGEST_WORD = 11  # what fits beside a wide buddy
PLAIN = str.maketrans({"\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"', "\u2013": "-", "\u2014": "-"})


def plain(name):
    """The nearest thing the screen's letters can show."""
    letters = unicodedata.normalize("NFKD", name.translate(PLAIN))
    return " ".join("".join(c for c in letters if " " <= c <= "~").split())


def read(text, buddies):
    known = {b.lower(): b for b in buddies}
    names, notes = {}, []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = re.split(r"[=:]", line, maxsplit=1)
        buddy = known.get(" ".join(parts[0].split()).lower())
        if len(parts) < 2 or not buddy:
            notes.append(f'Skipped "{line}": it should start with a buddy from the list, then =')
            continue
        wanted = parts[1].strip()
        name = plain(wanted)
        if not wanted:
            continue
        if not name:
            notes.append(f'{buddy} keeps its name: the screen can\'t show "{wanted}"')
        elif len(name) > LONGEST or max(map(len, name.split())) > LONGEST_WORD:
            notes.append(f'{buddy} keeps its name: "{name}" is too long. Up to {LONGEST} letters, {LONGEST_WORD} in one word')
        else:
            if name != wanted:
                notes.append(f'{buddy} is "{name}" on the screen, which can\'t show "{wanted}"')
            names[buddy] = name
    return names, notes


def main():
    buddies = re.findall(r'"([^"]+)"', (HERE.parent / "firmware" / "lineup.h").read_text(encoding="utf-8"))
    names, notes = read((HERE / "names.txt").read_text(encoding="utf-8-sig", errors="replace"), buddies)
    for note in notes:
        print("names.txt:", note.encode("ascii", "backslashreplace").decode())
    quote = lambda s: '"' + re.sub(r'([\\"?])', r"\\\1", s) + '"'
    rows = [f"  {{{quote(b)}, {quote(n)}}},\n" for b, n in names.items()] or ['  {"", ""},\n']
    made = "// Made by names/names.py from names/names.txt\nconst char* const GIVEN_NAMES[][2] = {\n" + "".join(rows) + "};\n"
    out = Path(sys.argv[1])
    if not out.exists() or out.read_text(encoding="utf-8") != made:
        out.write_text(made, encoding="utf-8")


if __name__ == "__main__":
    main()
