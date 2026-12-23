#!/usr/bin/env python3
"""Makes the pictures in docs/img for the README. Needs Pillow.

Run `make -C test sim` (for test/shots) and `make -C emulator test` (for the
emulator and the AUTOPLAY build) first. The moving picture is the real
program on the emulated Arduboy with the test bot driving; after a change to
the circuits, the odds or the driving, pick another stretch with CLIP.
"""
import pathlib
import subprocess
import tempfile

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
SHOTS = ROOT / "test" / "shots"
OUT = ROOT / "docs" / "img"

# A suspended run put in the save: seed, race, hull. Then the frames shown,
# in steps of 4 (15 a second), counted from the flag.
CLIP = dict(seed=0xBEEF, race=3, hull=10, first=484, last=662)

SHEETS = {
    "race": [("title", 0), ("countdown", 0), ("race", 1), ("drift", 1), ("pause", 0), ("result", 0)],
    "weapons": [("guide", 0), ("armed", 0), ("used", 1), ("used", 3), ("hurt", 0), ("plating", 0)],
    "run": [("garage", 1), ("fork", 0), ("warlord", 0), ("duel", 1), ("beaten", 0), ("continue", 0)],
}


def still(name, n):
    """The n-th screenshot of that name, as the 128x64 screen."""
    files = sorted(SHOTS.glob(f"[0-9][0-9]_{name}.png"))
    return screen(files[n])


def screen(path):
    return Image.open(path).convert("L").resize((128, 64), Image.NEAREST).point(lambda v: 255 * (v > 127))


def sheet(name, shots, cols=3, scale=3, gap=8):
    w, h = 128 * scale, 64 * scale
    rows = -(-len(shots) // cols)
    out = Image.new("L", (cols * (w + gap) + gap, rows * (h + gap) + gap), 90)
    for i, s in enumerate(shots):
        out.paste(still(*s).resize((w, h), Image.NEAREST), (gap + i % cols * (w + gap), gap + i // cols * (h + gap)))
    out.save(OUT / f"{name}.png", optimize=True)


def clip(c, scale=4):
    save = [0xA7, c["race"], c["seed"] & 255, c["seed"] >> 8, 0, c["hull"], 0, 0, 0, 0, 0]
    steps = ["frames 90"] + [f"poke-eeprom {600 + i} {v}" for i, v in enumerate(save)]
    steps += ["reset", "frames 60", "press A", "frames 10", "press UP", "press A", "frames 190"]
    steps += [f"frames {4 * c['first']}"]
    n = c["last"] - c["first"]
    for i in range(n):
        steps += ["frames 4", f"shot f{i:04d}"]
    with tempfile.TemporaryDirectory() as tmp:
        d = pathlib.Path(tmp)
        (d / "clip.txt").write_text("\n".join(steps) + "\n")
        subprocess.run([ROOT / "build/ardurun", ROOT / "build/DustNRustAuto/DustNRustAuto.hex",
                        "--script", d / "clip.txt", "--shots", d, "--quiet"], check=True, stdout=subprocess.DEVNULL)
        size = (128 * scale, 64 * scale)
        frames = [screen(d / f"f{i:04d}.png").resize(size, Image.NEAREST).convert("1") for i in range(n)]
    frames[0].save(OUT / "play.gif", save_all=True, append_images=frames[1:], duration=70, loop=0, optimize=True)


for name, shots in SHEETS.items():
    sheet(name, shots)
clip(CLIP)
for f in sorted(OUT.iterdir()):
    print(f"{f.name}: {f.stat().st_size // 1024} KB")
