# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import shutil
from pathlib import Path

import arcana_tarot as arcana

NON_ASCII = "Zoë タロット Ωmega"


def test_a_deck_under_a_non_ascii_path_loads(tmp_path: Path, fixtures_dir: Path) -> None:
    deck_dir = tmp_path / NON_ASCII
    shutil.copytree(fixtures_dir / "validation" / "images" / "images-valid", deck_dir)

    deck = arcana.load_deck(deck_dir)
    assert deck.metadata.name == "Good Images"

    fool = deck.find_card(arcana.card_id.parse("major_arcana.00"))
    assert fool is not None
    assert all(image.path.is_file() for image in fool.images)
    assert {image.path.parent.parent.parent for image in fool.images} == {deck_dir}

    assert arcana.validate(deck) == []

    lib = arcana.deck_library(arcana.library_options(roots=[tmp_path]))
    (summary,) = lib.decks()
    assert summary.directory_name == NON_ASCII
    assert summary.path == deck_dir
    assert summary.icon == deck_dir / "icon.png"
