# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

from pathlib import Path

import arcana_tarot as arcana
import pytest


@pytest.fixture
def surrogate_deck(fixtures_dir: Path) -> arcana.deck:
    return arcana.load_deck(fixtures_dir / "loader" / "surrogate-deck")


def card_of(deck: arcana.deck, canonical: str) -> arcana.card:
    found = deck.find_card(arcana.card_id.parse(canonical))
    assert found is not None
    return found


def test_a_surrogate_reads_back(surrogate_deck: arcana.deck) -> None:
    fool = card_of(surrogate_deck, "major_arcana.00")

    [image] = fool.images
    assert image.kind == arcana.image_kind.surrogate
    assert image.source_dir == "surrogate"

    surrogate = fool.surrogate()
    assert surrogate is not None
    assert surrogate == image.surrogate

    first = surrogate.palette[0]
    assert first.hex == "#e8d5a3"
    assert (first.r, first.g, first.b) == (0xE8, 0xD5, 0xA3)
    assert repr(first) == "rgb8('#e8d5a3')"
    assert [c.hex for c in surrogate.palette] == ["#e8d5a3", "#2b4a6f", "#8c3b2e", "#d9d2c4"]
    assert surrogate.palette_weights == pytest.approx([0.41, 0.27, 0.18, 0.14])
    assert surrogate.thumbhash == "1QcSHQRnh493V4dIh4eXh1h4kJUI"


def test_rgb8_is_read_only(surrogate_deck: arcana.deck) -> None:
    surrogate = card_of(surrogate_deck, "major_arcana.00").surrogate()
    assert surrogate is not None

    with pytest.raises(AttributeError):
        surrogate.palette[0].r = 0  # type: ignore[misc]


def test_a_variant_has_its_own_surrogate(surrogate_deck: arcana.deck) -> None:
    lovers = card_of(surrogate_deck, "major_arcana.06")

    plain = lovers.surrogate()
    two_women = lovers.surrogate("two_women")
    assert plain is not None and two_women is not None

    assert plain != two_women
    assert two_women.palette[0].hex == "#b04a5a"
    assert lovers.surrogate(variant_key="two_women") == two_women
    assert lovers.surrogate(None) == plain


def test_absent_keys_read_as_empty(surrogate_deck: arcana.deck) -> None:
    thumbhash_only = card_of(surrogate_deck, "major_arcana.02").surrogate()
    assert thumbhash_only is not None
    assert thumbhash_only.palette == []
    assert thumbhash_only.palette_weights == []

    empty = card_of(surrogate_deck, "major_arcana.03").surrogate()
    assert empty is not None
    assert empty.thumbhash is None


def test_a_back_surrogate_is_not_an_image(surrogate_deck: arcana.deck) -> None:
    [classic] = surrogate_deck.card_backs
    assert classic.id == "classic"
    assert classic.image == Path()
    assert classic.surrogate is not None
    assert classic.surrogate.palette[0].hex == "#3a2c5e"


def test_is_surrogate_deck(surrogate_deck: arcana.deck, fixtures_dir: Path) -> None:
    assert surrogate_deck.is_surrogate_deck()

    mixed = arcana.load_deck(fixtures_dir / "loader" / "surrogate-mixed-deck")
    assert not mixed.is_surrogate_deck()
    assert card_of(mixed, "major_arcana.00").scalable_image() is not None


def test_read_surrogate_file(fixtures_dir: Path, tmp_path: Path) -> None:
    read = arcana.read_surrogate_file(
        fixtures_dir / "loader" / "surrogate-deck" / "surrogate" / "major_arcana" / "06.toml"
    )
    assert isinstance(read, arcana.surrogate_file)
    assert read.palette_weights == pytest.approx([0.5, 0.3, 0.2])

    bad = tmp_path / "00.toml"
    bad.write_text('palette = ["#E8D5A3"]\n')
    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.read_surrogate_file(bad)
    assert excinfo.value.code == arcana.error_code.parse_error

    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.read_surrogate_file(tmp_path / "absent.toml")
    assert excinfo.value.code == arcana.error_code.not_found
