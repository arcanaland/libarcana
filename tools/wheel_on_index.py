#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

"""Check whether this arcana-tarot has a wheel for a platform"""

import argparse
import fnmatch
import json
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path

DIST = "arcana-tarot"
HOSTS = {"pypi": "pypi.org", "testpypi": "test.pypi.org"}
VERSION = re.compile(r"project\(\s+arcana\s+VERSION\s+(?P<value>[0-9][0-9.]*)")


def project_version() -> str:
    match = VERSION.search(Path("CMakeLists.txt").read_text(encoding="utf-8"))
    if match is None:
        raise RuntimeError("no project version in CMakeLists.txt")
    return match["value"]


def platform_tags(filename: str) -> list[str]:
    # name-version[-build]-python-abi-platform.whl
    return filename.removesuffix(".whl").rsplit("-", 1)[-1].split(".")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--index", choices=sorted(HOSTS), required=True)
    parser.add_argument(
        "--platform", required=True, help="fnmatch pattern for a platform tag, e.g. 'macosx_*_arm64'"
    )
    args = parser.parse_args()

    try:
        version = project_version()
        url = f"https://{HOSTS[args.index]}/pypi/{DIST}/{version}/json"
        print(f"checking {url}")
        try:
            with urllib.request.urlopen(url, timeout=30) as response:
                files = json.load(response)["urls"]
        except urllib.error.HTTPError as error:
            if error.code != 404:
                raise
            files = []
    except Exception as error:
        print(f"error: {error}", file=sys.stderr)
        return 2

    matches = [
        f["filename"]
        for f in files
        if f["filename"].endswith(".whl")
        and any(fnmatch.fnmatchcase(tag, args.platform) for tag in platform_tags(f["filename"]))
    ]

    if matches:
        print(f"{DIST} {version} has a {args.platform} wheel on {args.index}: {', '.join(matches)}")
        return 0
    print(f"{DIST} {version} has no {args.platform} wheel on {args.index}")

    return 1


if __name__ == "__main__":
    sys.exit(main())
