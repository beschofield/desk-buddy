# Desk buddy: notes for Claude

Read [START-HERE.md](START-HERE.md) first. It says where things stand and what is next.

## How to work on this

- Plain language. The owner is an amateur who has done a few electronics projects and is open to soldering.
- This repository is public. Never put personal names, emails, who it is for, or paths from someone's computer in files, commits or pages. The buddies' own names are fine.
- Commit only when asked. Ask separately before each merge to `main`.
- Work on `characters`. To merge, fast-forward and push: `git push origin characters:main`. Don't use GitHub's merge button, because it puts the account's profile name on the commit.
- Commit with the GitHub no-reply address (`git log -1` shows it). Set it on a new computer before the first commit.
- Ask before downloading files.
- Name ideas, jokes and examples: no Harry Potter references, near-matches included.
- Parts lists must be complete the first time: every small part and tool, with exact values, amounts, a specific item to order, what it is for, and whether it is optional. Don't assume any part or tool is at home. Lead-free solder only.

## Case design

- Talk a new direction through in words before drawing it.
- Minimal and artistic, a little mid-century modern. "Minimal" means less material, thin and small. It doesn't mean plain: a playful idea is wanted.
- The case mustn't outshine the characters.
- Before the real cases are printed, go through the print settings in [case/models-3d/README.md](case/models-3d/README.md) with the owner, without being asked.

## Checks

- `tests/run.sh` after any firmware change. See [tests/README.md](tests/README.md).
- `board/install.sh` builds and installs on the board. Opening the board's USB port restarts it, and only one program can use the port. Where the board can't be plugged in, `board/install.sh files` builds for flashing from a browser: see [board/README.md](board/README.md).
- The chip has no hardware for decimals. Keep `firmware/gfx.cpp` in whole numbers.
- After changing `site/page.html` or a character: `python3 site/publish.py`. The web page doesn't update by itself.
