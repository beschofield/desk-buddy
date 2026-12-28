#!/usr/bin/env python3
"""Compile the firmware for the browser and pack it into one page.

    python simulator/build.py          build once
    python simulator/build.py --watch  build, open it, and rebuild on every save

Needs Emscripten (https://emscripten.org). Results go in simulator/out:
    simulator.html  double-click to open, on any computer
    firmware.wasm   just the firmware, to load into a simulator you already have open
"""
import base64, functools, http.server, importlib.util, os, shutil, socketserver, subprocess, sys, threading, time, webbrowser
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
OUT = HERE / "out"
MEMORY_KB = 384  # see "What it can't tell you" in simulator/README.md
PORT = 8793


def git(*args):
    try:
        done = subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)
        return done.stdout.strip() if done.returncode == 0 else ""
    except FileNotFoundError:
        return ""


def label():
    commit = git("rev-parse", "--short", "HEAD") or os.environ.get("GITHUB_SHA", "")[:7]
    branch = git("branch", "--show-current") or os.environ.get("GITHUB_REF_NAME", "")
    edited = " + edits" if git("status", "--porcelain", "--", "firmware") else ""
    parts = [branch, commit + edited, datetime.now().strftime("%b %d %H:%M")]
    text = ", ".join(p for p in parts if p)
    return "".join(ch for ch in text if ch.isalnum() or ch in " ,:+-_./")


def sources():
    return sorted((ROOT / "firmware").glob("*.cpp")) + [HERE / "board_sim.cpp"]


def build():
    compiler = shutil.which("em++")
    if not compiler:
        sys.exit("Emscripten isn't installed, or isn't on your PATH. Get it from https://emscripten.org")
    OUT.mkdir(exist_ok=True)
    (OUT / "label.h").write_text(f'#define FIRMWARE_LABEL "{label()}"\n')
    if subprocess.run([sys.executable, str(ROOT / "names" / "names.py"), str(OUT / "given_names.h")]).returncode:
        return False
    wasm = OUT / "firmware.wasm"
    done = subprocess.run([
        compiler, *map(str, sources()), "-include", str(OUT / "label.h"), "-I", str(OUT), "-o", str(wasm),
        "-std=c++20", "-O2", "-Wall", "-Wextra", "-fno-exceptions", "-fno-rtti",
        "-sSTANDALONE_WASM", "--no-entry", "-sSTACK_SIZE=16384",
        f"-sINITIAL_MEMORY={MEMORY_KB * 1024}", "-sALLOW_MEMORY_GROWTH=0"])
    if done.returncode:
        return False
    page = (HERE / "page.html").read_text(encoding="utf-8")
    code = base64.b64encode(wasm.read_bytes()).decode()
    try:
        site = base64.b64encode(choosing_page().encode()).decode()
    except Exception as problem:  # a half-finished edit shouldn't stop --watch
        print(f"Couldn't build the page from site/ and index.html: {problem!r}")
        return False
    (OUT / "simulator.html").write_text(page.replace("/*FIRMWARE*/", code).replace("/*SITE*/", site), encoding="utf-8")
    print(f"Built simulator/out/simulator.html ({wasm.stat().st_size // 1024} KB of firmware)")
    return True


def choosing_page():
    """The page from site/, to put on the simulator's pretend computer."""
    spec = importlib.util.spec_from_file_location("site_build", ROOT / "site" / "build.py")
    site = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(site)
    return site.page(simulator=True)


def stamp():
    files = [*(ROOT / "firmware").iterdir(), *(ROOT / "names").iterdir(), HERE / "board_sim.cpp", HERE / "page.html", ROOT / "index.html", *(ROOT / "site").iterdir()]
    return tuple(f.stat().st_mtime_ns for f in files if f.is_file())


class Server(socketserver.ThreadingTCPServer):  # http.server's own class can stall for 30 seconds on a Mac
    allow_reuse_address = os.name != "nt"
    daemon_threads = True


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


def watch():
    seen = stamp()
    build()
    handler = functools.partial(Quiet, directory=str(OUT))
    server = Server(("127.0.0.1", PORT), handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    address = f"http://127.0.0.1:{PORT}/simulator.html"
    print(f"Open at {address}. Save a firmware file and it reloads. Ctrl+C to stop.", flush=True)
    if "--no-open" not in sys.argv:
        webbrowser.open(address)
    try:
        while True:
            time.sleep(0.4)
            if stamp() != seen:
                seen = stamp()
                build()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    if "--watch" in sys.argv:
        watch()
    else:
        sys.exit(0 if build() else 1)
