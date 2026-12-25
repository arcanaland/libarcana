# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import arcana_tarot as arcana
import pytest


def test_is_custom_name() -> None:
    assert arcana.is_custom_name("princess")
    assert arcana.is_custom_name("happy_squirrel")
    assert arcana.is_custom_name("name_template")

    assert not arcana.is_custom_name("cups")
    assert not arcana.is_custom_name("ace")
    assert not arcana.is_custom_name("major_arcana")
    assert not arcana.is_custom_name("7stars")
    assert not arcana.is_custom_name("Stars")
    assert not arcana.is_custom_name("")


def test_a_canonical_suit_holds_a_custom_rank() -> None:
    princess = arcana.card_id.parse("minor_arcana.cups.princess")
    assert princess.cls == arcana.card_class.custom_minor
    assert princess.suit_key == "cups"
    assert princess.custom_id == "princess"
    assert princess.to_canonical() == "minor_arcana.cups.princess"

    assert arcana.card_id.parse("minor_arcana.stars.ace") == arcana.card_id.custom_minor(
        "stars", "ace"
    )


@pytest.mark.parametrize(
    "text",
    [
        "major_arcana.wands",
        "minor_arcana.ace.ace",
        "minor_arcana.stars.wands",
        "minor_arcana.cups.name_template",
        "minor_arcana.name_template.ace",
    ],
)
def test_reserved_names_do_not_parse(text: str) -> None:
    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.card_id.parse(text)

    assert excinfo.value.code == arcana.error_code.parse_error


def test_card_reference_with_a_variant() -> None:
    lovers = arcana.card_reference.parse("major_arcana.06:two_women")
    assert lovers.card == arcana.card_id.standard_major(6)
    assert lovers.variant_key == "two_women"
    assert lovers.to_canonical() == "major_arcana.06:two_women"
    assert lovers == arcana.card_reference.parse("major_arcana.06:two_women")
    assert repr(lovers) == "<card_reference major_arcana.06:two_women>"


def test_a_bare_card_reference() -> None:
    bare = arcana.card_reference.parse("minor_arcana.cups.princess")
    assert bare.card == arcana.card_id.custom_minor("cups", "princess")
    assert bare.variant_key is None
    assert bare.to_canonical() == "minor_arcana.cups.princess"


@pytest.mark.parametrize(
    "text", ["major_arcana.06:cups", "major_arcana.06:a:b", "major_arcana.06:", ":two_women"]
)
def test_malformed_card_references(text: str) -> None:
    with pytest.raises(arcana.deck_error) as excinfo:
        arcana.card_reference.parse(text)

    assert excinfo.value.code == arcana.error_code.parse_error


@pytest.mark.parametrize(
    ("one", "same", "other"),
    [
        (
            arcana.card_id.standard_major(0),
            arcana.card_id.parse("major_arcana.00"),
            arcana.card_id.standard_major(1),
        ),
        (
            arcana.card_id.custom_minor("stars", "ace"),
            arcana.card_id.parse("minor_arcana.stars.ace"),
            arcana.card_id.custom_minor("stars", "two"),
        ),
        (
            arcana.card_reference.parse("major_arcana.06:two_women"),
            arcana.card_reference.parse("major_arcana.06:two_women"),
            arcana.card_reference.parse("major_arcana.06"),
        ),
        (arcana.rgb8(0xE8, 0xD5, 0xA3), arcana.rgb8.from_hex("#e8d5a3"), arcana.rgb8(0, 0, 0)),
    ],
)
def test_identities_hash_by_value(one: object, same: object, other: object) -> None:
    assert one is not same
    assert one == same
    assert hash(one) == hash(same)
    assert {one: "found"}[same] == "found"
    assert other not in {one}


def test_card_ids_are_read_only() -> None:
    fool = arcana.card_id.standard_major(0)
    with pytest.raises(AttributeError):
        fool.number = 1  # ty: ignore[invalid-assignment]

    lovers = arcana.card_reference.parse("major_arcana.06:two_women")
    with pytest.raises(AttributeError):
        lovers.variant_key = None  # ty: ignore[invalid-assignment]


@pytest.mark.parametrize("identity", [arcana.card_id, arcana.card_reference])
def test_an_identity_is_never_empty(identity: type) -> None:
    with pytest.raises(TypeError):
        identity()


def test_reassigning_a_cards_id_leaves_the_old_id_alone() -> None:
    card = arcana.card()
    card.id = arcana.card_id.standard_major(0)
    seen = {card.id: "fool"}
    card.id = arcana.card_id.standard_major(1)

    assert card.id == arcana.card_id.standard_major(1)
    assert seen[arcana.card_id.standard_major(0)] == "fool"
