# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

from pathlib import Path

import arcana_tarot as arcana
import pytest


@pytest.fixture
def deck_root(tmp_path: Path) -> Path:
    root = tmp_path / "example-tarot"
    root.mkdir()
    (root / "deck.toml").write_text(
        "\n".join(
            [
                "[deck]",
                'schema_version = "2.0"',
                'name = "Example Tarot"',
                'version = "1.0"',
                'identifier = "org.example/deck/example-tarot"',
                "",
            ]
        )
    )
    return root


@pytest.fixture
def png(tmp_path: Path) -> Path:
    source = tmp_path / "art.png"
    source.write_bytes(b"\x89PNG\r\n\x1a\n")
    return source


def test_a_written_image_loads(deck_root: Path, png: Path) -> None:
    ref = arcana.card_reference.parse("major_arcana.06:two_women")
    written = arcana.write_card_image(deck_root, "h1200", ref, png)
    assert written == deck_root / "h1200" / "major_arcana" / "06.two_women.png"

    deck = arcana.load_deck(deck_root)
    lovers = deck.find_card(ref.card)
    assert lovers is not None
    image = lovers.best_raster_for_height(1200, "two_women")
    assert image is not None
    assert image.path == written


def test_a_written_back_loads(deck_root: Path, png: Path) -> None:
    written = arcana.write_card_back_image(str(deck_root), "h750", "classic", str(png))
    assert written == deck_root / "h750" / "card_backs" / "classic.png"

    [design] = arcana.load_deck(deck_root).card_backs
    assert design.id == "classic"
    assert design.image == written


def test_a_refused_write_raises(deck_root: Path, png: Path) -> None:
    fool = arcana.card_reference.parse("major_arcana.00")

    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.write_card_image(deck_root, "scalable", fool, png)
    assert excinfo.value.code == arcana.error_code.invalid_argument

    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.write_card_back_image(deck_root, "h1200", "cups", png)
    assert excinfo.value.code == arcana.error_code.invalid_argument

    assert sorted(p.name for p in deck_root.iterdir()) == ["deck.toml"]


def test_a_back_is_looked_up_by_size(fixtures_dir: Path) -> None:
    deck = arcana.load_deck(fixtures_dir / "loader" / "back-sizes-deck")
    [classic] = [design for design in deck.card_backs if design.id == "classic"]

    assert [image.source_dir for image in classic.images] == ["ansi16", "ansi32", "h1200", "h750"]

    best = classic.best_raster_for_height(target_height=800)
    assert best is not None
    assert best.source_dir == "h1200"

    lines = classic.best_ansi_for_lines(target_lines=20)
    assert lines is not None
    assert lines.lines == 16

    assert classic.scalable_image() is None
