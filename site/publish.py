#!/usr/bin/env python3
"""Build the page and put it on the web, at https://beschofield.github.io/desk-buddy/

    python site/publish.py

GitHub serves whatever is on the gh-pages branch. This adds the new page there without touching
the branch you are on. It takes a minute or two to show up.
"""
import subprocess
from pathlib import Path

import build

ROOT = Path(__file__).resolve().parent.parent


def git(*args, text=""):
    return subprocess.run(["git", *args], cwd=ROOT, input=text.encode(), stdout=subprocess.PIPE,
                          check=True).stdout.decode().strip()


page = git("hash-object", "-w", "--stdin", text=build.page())
empty = git("hash-object", "-w", "--stdin")
# .nojekyll tells GitHub to serve the page exactly as it is
tree = git("mktree", text=f"100644 blob {empty}\t.nojekyll\n100644 blob {page}\tindex.html\n")

live = git("ls-remote", "origin", "refs/heads/gh-pages").split("\t")[0]
if live:
    git("fetch", "-q", "origin", "refs/heads/gh-pages")
if live and git("rev-parse", live + "^{tree}") == tree:
    print("Nothing to do: the page on the web already matches.")
else:
    commit = git("commit-tree", tree, *(["-p", live] if live else []), "-m", "Update the choosing page")
    git("push", "-q", "origin", f"{commit}:refs/heads/gh-pages")
    print("Sent. In a minute or two it will be at https://beschofield.github.io/desk-buddy/")
