#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

"""Check that a pip-installed `arcana_tarot` imports and works.

Run from a directory that is not the repo root.
"""

import ast
import sys
from pathlib import Path

import arcana_tarot
import arcana_tarot.esoterica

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

extensions = sorted(p.name for p in package_dir.iterdir() if p.suffix in (".so", ".pyd"))
print(f"extensions in {package_dir.name}/ = {extensions}")
if len(extensions) != 1 or not extensions[0].startswith("_core."):
    sys.exit(f"expected exactly one extension named _core.*.so or _core.*.pyd, found {extensions}")

stubs = {
    arcana_tarot: package_dir / "_core" / "__init__.pyi",
    arcana_tarot.esoterica: package_dir / "_core" / "esoterica.pyi",
}

for module in stubs:
    missing = [name for name in module.__all__ if not hasattr(module, name)]
    if missing:
        sys.exit(f"{module.__name__}.__all__ names what it does not export: {missing}")

# Type information
for marker in (package_dir / "py.typed", *stubs.values()):
    if not marker.is_file():
        sys.exit(f"{marker.relative_to(package_dir)} is not installed beside {init.name}")

for module, path in stubs.items():
    stubbed = set()
    for node in ast.parse(path.read_text(encoding="utf-8")).body:
        if isinstance(node, (ast.ClassDef, ast.FunctionDef)):
            stubbed.add(node.name)
        elif isinstance(node, ast.AnnAssign) and isinstance(node.target, ast.Name):
            stubbed.add(node.target.id)
        elif isinstance(node, ast.Assign):
            stubbed.update(t.id for t in node.targets if isinstance(t, ast.Name))
        elif isinstance(node, ast.ImportFrom):
            # a stub re-exports only `import x as x`
            stubbed.update(a.name for a in node.names if a.asname == a.name)
    unstubbed = sorted(set(module.__all__) - stubbed)
    if unstubbed:
        sys.exit(f"__all__ names missing from {path.name}: {unstubbed}")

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

book = repo_root / "tests" / "fixtures" / "esoterica" / "minimal.toml"
name = arcana_tarot.esoterica.load_commentary(book).metadata.name
print(f"name of {book.name} = {name}")
if name != "Cups Tarot Meanings":
    sys.exit(f"unexpected name for {book.name}: {name}")


# Palette extraction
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


CHANNEL_TOLERANCE = 4
WEIGHT_TOLERANCE = 0.01

golden = {
    gradient: [
        ("#96dab8", 0.295),
        ("#548e72", 0.204),
        ("#db7297", 0.175),
        ("#a13a5d", 0.166),
        ("#3b3030", 0.16),
    ],
    vignette: [
        ("#47814f", 0.254),
        ("#5381be", 0.252),
        ("#9f814d", 0.183),
        ("#bc81c9", 0.165),
        ("#e1816c", 0.145),
    ],
    noise: [
        ("#768c77", 0.251),
        ("#997f8e", 0.211),
        ("#707178", 0.207),
        ("#87a67c", 0.174),
        ("#815b8d", 0.157),
    ],
}


def channels(hex_color):
    return [int(hex_color[i : i + 2], 16) for i in (1, 3, 5)]


def near_golden(actual, expected):
    if len(actual) != len(expected):
        return False
    unused = list(actual)
    for hex_color, weight in expected:
        match = next(
            (
                entry
                for entry in unused
                if abs(entry[1] - weight) <= WEIGHT_TOLERANCE
                and all(
                    abs(a - e) <= CHANNEL_TOLERANCE
                    for a, e in zip(channels(entry[0]), channels(hex_color))
                )
            ),
            None,
        )
        if match is None:
            return False
        unused.remove(match)
    return True


for image, expected in golden.items():
    surrogate = arcana_tarot.surrogate_file.from_rgba(image(), WIDTH, HEIGHT)
    actual = [(c.hex, w) for c, w in zip(surrogate.palette, surrogate.palette_weights)]
    print(f"extracted from {image.__name__} = {actual!r}")
    if not near_golden(actual, expected):
        sys.exit(f"{image.__name__} extracted to {actual!r}, expected near {expected!r}")

print("ok")
