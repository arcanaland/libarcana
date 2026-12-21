# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import os
import sys
from pathlib import Path

import arcana_tarot as arcana
import pytest

from conftest import write_broken_deck, write_deck


def non_utf8_root(tmp_path: Path) -> Path:
    if (sys.getfilesystemencoding(), sys.getfilesystemencodeerrors()) != (
        "utf-8",
        "surrogateescape",
    ):
        pytest.skip("needs undecodable bytes in a file name")

    root = Path(os.fsdecode(os.fsencode(tmp_path) + b"/Zo\xeb"))
    try:
        root.mkdir()
    except OSError:
        pytest.skip("this filesystem refuses a name that is not UTF-8")
    return root


def assert_escaped(error: arcana.deck_error) -> None:
    assert error.code == arcana.error_code.parse_error
    assert isinstance(error.message, str)
    assert "\\xeb" in error.message
    error.message.encode("utf-8")
    assert str(error) == error.message


def test_load_deck_raises_on_a_non_utf8_path(tmp_path: Path) -> None:
    deck = write_broken_deck(non_utf8_root(tmp_path), "invalid-tarot")

    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.load_deck(deck)

    assert_escaped(excinfo.value)


def test_library_load_raises_on_a_non_utf8_path(tmp_path: Path) -> None:
    root = non_utf8_root(tmp_path)
    write_broken_deck(root, "invalid-tarot")
    lib = arcana.deck_library(arcana.library_options(roots=[root]))

    with pytest.raises(arcana.deck_error) as excinfo:
        lib.load("invalid-tarot")

    assert_escaped(excinfo.value)


def test_non_utf8_text_on_other_fields_raises_rather_than_crashing(
    tmp_path: Path,
) -> None:
    root = non_utf8_root(tmp_path)
    write_broken_deck(root, "invalid-tarot")
    write_deck(root, "invalid-tarot-ok")
    (root / "invalid-tarot-ok").rename(root / os.fsdecode(b"invalid-tar\xebt"))
    lib = arcana.deck_library(arcana.library_options(roots=[root]))

    # Expected to change once the library hands paths over as UTF-8
    with pytest.raises(UnicodeDecodeError):
        _ = [summary.directory_name for summary in lib.decks()]

    (bad,) = lib.malformed_decks()
    with pytest.raises(UnicodeDecodeError):
        _ = bad.problem.message
