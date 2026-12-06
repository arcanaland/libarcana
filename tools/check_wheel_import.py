#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

"""Check that a pip-installed `arcana_tarot` imports and works.

Run from a directory that is not the repo root.
"""

import sys
from pathlib import Path

import arcana_tarot

init = Path(arcana_tarot.__file__).resolve()
package_dir = init.parent
print(f"arcana_tarot.__file__ = {init}")

venv = Path(sys.prefix).resolve()
if venv not in package_dir.parents:
    sys.exit(f"imported arcana_tarot from {init}, which is not under the venv {venv}")

repo_root = Path(__file__).resolve().parent.parent
for build_dir in (repo_root / "build" / "python", repo_root / "build" / "RelWithDebInfo"):
    if build_dir in package_dir.parents:
        sys.exit(f"imported arcana_tarot from a CMake build tree: {init}")

if init.name != "__init__.py":
    sys.exit(f"arcana_tarot is not a package: {init}")

extensions = sorted(p.name for p in package_dir.glob("*.so"))
print(f"extensions in {package_dir.name}/ = {extensions}")
if len(extensions) != 1 or not extensions[0].startswith("_core."):
    sys.exit(f"expected exactly one extension named _core.*.so, found {extensions}")

missing = [name for name in arcana_tarot.__all__ if not hasattr(arcana_tarot, name)]
if missing:
    sys.exit(f"__all__ names that the package does not export: {missing}")

# quick smoke test
alt_root = repo_root / "tests" / "fixtures" / "loader" / "library-root-alt"
library = arcana_tarot.deck_library(arcana_tarot.library_options(roots=[alt_root]))
names = [deck.directory_name for deck in library.decks()]
print(f"decks under {alt_root.name} = {names}")

expected = ["deck-broken", "deck-three", "deck-two"]
if names != expected:
    sys.exit(f"expected {expected}, got {names}")

valid = repo_root / "tests" / "fixtures" / "validation" / "backs" / "backs-valid"
findings = arcana_tarot.validate(arcana_tarot.load_deck(valid))
print(f"findings for {valid.name} = {findings}")
if findings != []:
    sys.exit(f"expected no findings for {valid.name}, got {findings}")


# Palette extraction must be byte-identical on every platform a wheel is built
# for, and this script is the only place those platforms run library code. The
# images and texts match tests/surrogate_extract_test.cpp.
WIDTH, HEIGHT = 300, 450


def ramp(value, span):
    return value * 255 // span


def gradient():
    pixels = bytearray()
    for y in range(HEIGHT):
        for x in range(WIDTH):
            r, g = ramp(x, WIDTH - 1), ramp(y, HEIGHT - 1)
            pixels += bytes((r, g, ramp(x + y, WIDTH + HEIGHT - 2), 255))
    return pixels


def vignette():
    pixels = bytearray()
    for y in range(HEIGHT):
        for x in range(WIDTH):
            corner = (x < 60 or x >= WIDTH - 60) and (y < 60 or y >= HEIGHT - 60)
            r, b = 255 - ramp(x, WIDTH - 1), ramp(y, HEIGHT - 1)
            pixels += bytes((r, 128, b, 0 if corner else 200))
    return pixels


def noise():
    mask = (1 << 64) - 1
    state = 42
    pixels = bytearray()
    for _ in range(WIDTH * HEIGHT):
        state = (state + 0x9E3779B97F4A7C15) & mask
        z = state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & mask
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & mask
        z ^= z >> 31
        pixels += bytes((z & 0xFF, (z >> 8) & 0xFF, (z >> 16) & 0xFF, 255))
    return pixels


golden = {
    gradient: (
        'palette = ["#c54a76", "#58866f", "#60d9a4", "#483034", "#d3c0c6"]\n'
        "palette_weights = [0.236, 0.2, 0.199, 0.192, 0.172]\n"
    ),
    vignette: (
        'palette = ["#47814f", "#5381be", "#9f814d", "#bc81c9", "#e1816c"]\n'
        "palette_weights = [0.254, 0.252, 0.183, 0.165, 0.145]\n"
    ),
    noise: (
        'palette = ["#768c77", "#997f8e", "#707178", "#87a67c", "#815b8d"]\n'
        "palette_weights = [0.252, 0.211, 0.207, 0.173, 0.157]\n"
    ),
}

for image, expected in golden.items():
    surrogate = arcana_tarot.surrogate_file.from_rgba(image(), WIDTH, HEIGHT)
    body = surrogate.to_toml().split("\n", 1)[1]
    print(f"extracted from {image.__name__} = {body!r}")
    if body != expected:
        sys.exit(f"{image.__name__} extracted to {body!r}, expected {expected!r}")

print("ok")
