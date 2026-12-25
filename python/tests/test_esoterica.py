# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import gc
from collections.abc import Mapping
from pathlib import Path

import arcana_tarot as arcana
import arcana_tarot.esoterica as esoterica
import pytest


@pytest.fixture
def book(fixtures_dir: Path) -> esoterica.commentary:
    return esoterica.load_commentary(fixtures_dir / "esoterica" / "full.toml")


def fool_of(book: esoterica.commentary) -> esoterica.entry_content:
    return book.cards[arcana.card_id.standard_major(0)]


def test_all_is_exactly_the_public_names_of_the_submodule() -> None:
    public = {name for name in dir(arcana._core.esoterica) if not name.startswith("_")}
    assert set(esoterica.__all__) == public


def test_nothing_is_reexported_at_the_top_level() -> None:
    assert set(esoterica.__all__).isdisjoint(arcana.__all__)


def test_metadata(book: esoterica.commentary) -> None:
    metadata = book.metadata

    assert metadata.schema_version == "1.0"
    assert metadata.identifier == "org.example/esoterica/standard-tarot-notes"
    assert metadata.name == "Notes on Standard Tarot Meanings"
    assert metadata.license == "CC0-1.0"
    assert metadata.type == esoterica.commentary_type.manuscript
    assert metadata.type_name == "manuscript"
    assert metadata.version == "3"
    assert metadata.author == "Pixie Harris"
    assert metadata.relation == esoterica.work_relation.annotates
    assert metadata.relation_name == "annotates"
    assert metadata.citation == "Kept in the margins, 2026"
    assert metadata.description == "What the guidebook left out."
    assert metadata.default_language == "en-GB"
    assert metadata.translates == "org.example/esoterica/standard-tarot-notes-original"
    assert metadata.copyright == "2026 Pixie Harris"
    assert metadata.attribution == "Notes by Pixie Harris"
    assert metadata.redistribution == arcana.sharing_terms.full
    assert metadata.derivation == arcana.sharing_terms.none
    assert metadata.tags == ["notes", "guidebook"]
    assert metadata.effective_language() == "en-GB"
    assert metadata == book.metadata
    assert metadata != esoterica.commentary_metadata()


def test_related(book: esoterica.commentary) -> None:
    pattern, about, other = book.metadata.related

    assert pattern.rel == esoterica.commentary_rel.pattern
    assert about.rel == esoterica.commentary_rel.about
    assert about.rel_name == "about"
    assert about.target == "org.example/deck/example-tarot"
    assert about.title == "Example Tarot"
    assert about.key == "example"
    assert other.rel == esoterica.commentary_rel.other
    assert pattern != about


def test_work(book: esoterica.commentary) -> None:
    work = book.metadata.work

    assert work is not None
    assert work.name == "Standard Tarot Meanings"
    assert work.author == "T. Spade"
    assert work.type == esoterica.commentary_type.book
    assert work.type_name == "book"
    assert work.publisher == "Standard Playing Cards, Inc"
    assert work.published_date == "2019-04"
    assert work.isbn == "978-0-00-000000-0"
    assert work.url == "https://standard.example/meanings"
    assert work.rights_status == "https://rightsstatements.org/vocab/InC/1.0/"
    assert work != esoterica.commentary_work()


def test_passages_are_a_string_or_a_list(book: esoterica.commentary) -> None:
    passages = fool_of(book).passages

    assert passages == {
        "text": "The Fool leaves.\n\nThe cliff stays.",
        "keywords": ["leaving", "lightness"],
        "advice.work": "Pack less.",
        "reversed.advice.timing": "Later than hoped.",
        "x_margin": "See also the Moon.",
    }
    assert list(passages) == [
        "text",
        "keywords",
        "advice.work",
        "reversed.advice.timing",
        "x_margin",
    ]
    assert passages.get("theme") is None


def test_symbols_and_artwork(book: esoterica.commentary) -> None:
    content = fool_of(book)
    assert list(content.symbols) == ["little_dog", "cliff"]
    assert list(content.artwork) == ["example"]
    dog, cliff = content.symbols.values()
    note = content.artwork["example"]

    assert (dog.key, dog.label, dog.artwork) == ("little_dog", "The Dog?", "example")
    assert dog.text == ["It barks.", "It follows."]
    assert (cliff.text, cliff.label, cliff.artwork) == ("Where the picture ends.", None, None)
    assert (note.key, note.label, note.text) == ("example", "In this deck", "Drawn from behind.")
    assert content.undefined_slots == ["x_audio"]


def test_correspondences_keep_their_types(book: esoterica.commentary) -> None:
    values = fool_of(book).correspondences

    assert values == {
        "number": 0,
        "element": ["air", "spirit"],
        "x_weight": 1.5,
        "x_numbered": True,
        "x_mixed": [1, 2.5, False, "three"],
        "hebrew.letter": "aleph",
    }
    assert type(values["number"]) is int
    assert type(values["x_numbered"]) is bool

    mixed = values["x_mixed"]
    assert isinstance(mixed, list)
    assert [type(one) for one in mixed] == [int, float, bool, str]


def test_groups(book: esoterica.commentary) -> None:
    assert [group.to_key() for group in book.groups] == [
        "all",
        "suits.cups",
        "arcana.major",
        "classes.court",
        "ranks.page",
        "custom.lunar",
        "land.arcana/spread/celtic-cross#challenge",
    ]

    lunar = book.groups[esoterica.group_id(esoterica.group_family.custom, "lunar")]
    assert lunar.id.family == esoterica.group_family.custom
    assert lunar.id.member == "lunar"
    assert [card.to_canonical() for card in lunar.cards] == [
        "major_arcana.18",
        "minor_arcana.cups.queen",
    ]
    assert lunar.content.passages["text"] == "Read these as one."
    assert esoterica.group_id(esoterica.group_family.suits, "wands") not in book.groups


def test_cards(book: esoterica.commentary) -> None:
    assert [card.to_canonical() for card in book.cards] == [
        "major_arcana.00",
        "major_arcana.happy_squirrel",
        "minor_arcana.stars.comet",
    ]


def test_the_views_are_mappings(book: esoterica.commentary) -> None:
    fool, magician = arcana.card_id.standard_major(0), arcana.card_id.standard_major(1)
    cards = book.cards

    assert isinstance(cards, Mapping)
    assert isinstance(book.groups, Mapping)
    assert len(cards) == 3
    assert len(book.groups) == 7

    assert fool in cards
    assert magician not in cards
    assert cards.get(fool) == cards[fool]
    assert cards.get(magician) is None
    assert cards.get(magician, "nothing") == "nothing"
    with pytest.raises(KeyError) as excinfo:
        cards[magician]
    assert excinfo.value.args == (magician,)

    assert list(cards.keys()) == list(cards)
    assert list(cards.values()) == [cards[card] for card in cards]
    assert list(cards.items()) == [(card, cards[card]) for card in cards]
    assert cards == book.cards
    assert cards == dict(cards)
    assert cards != {}
    assert cards != list(cards)
    with pytest.raises(TypeError):
        hash(cards)


def test_a_view_refuses_a_key_of_another_type(book: esoterica.commentary) -> None:
    with pytest.raises(TypeError):
        book.cards.get("major_arcana.00")


def test_a_commentary_is_read_only(book: esoterica.commentary) -> None:
    fool = arcana.card_id.standard_major(0)
    content = book.cards[fool]

    with pytest.raises(TypeError):
        book.cards[fool] = content  # ty: ignore[invalid-assignment]
    for mapping in (
        content.passages,
        content.symbols,
        content.artwork,
        content.correspondences,
    ):
        with pytest.raises(TypeError):
            mapping["text"] = "Changed."  # ty: ignore[invalid-assignment]
    with pytest.raises(AttributeError):
        content.symbols["cliff"].label = "Changed."  # ty: ignore[invalid-assignment]

    for unmade in (esoterica.entry_content, esoterica.group_entry, esoterica.symbol):
        with pytest.raises(TypeError):
            unmade()


def test_group_ids_hash_by_value() -> None:
    cups = esoterica.group_id(esoterica.group_family.suits, "cups")
    same = esoterica.group_id(esoterica.group_family.suits, "cups")

    assert hash(cups) == hash(same)
    assert {cups: "water"}[same] == "water"
    assert esoterica.group_id() == esoterica.group_id(esoterica.group_family.all)
    assert repr(cups) == "<group_id suits.cups>"
    with pytest.raises(AttributeError):
        cups.member = "wands"  # ty: ignore[invalid-assignment]


def test_a_view_outlives_its_commentary(fixtures_dir: Path) -> None:
    book = esoterica.load_commentary(fixtures_dir / "esoterica" / "full.toml")
    cards, metadata = book.cards, book.metadata
    remaining = iter(book.groups)
    del book
    gc.collect()

    content = cards[arcana.card_id.standard_major(0)]
    dog = content.symbols["little_dog"]
    del cards, content
    gc.collect()

    assert dog.label == "The Dog?"
    assert repr(dog) == "<symbol little_dog>"
    assert next(remaining).to_key() == "all"
    assert metadata.author == "Pixie Harris"


def test_commentaries_compare_by_load(fixtures_dir: Path) -> None:
    path = fixtures_dir / "esoterica" / "minimal.toml"
    book = esoterica.load_commentary(path)

    assert book == book
    assert book != esoterica.load_commentary(path)
    assert book.path == path


@pytest.mark.parametrize(
    ("text", "code"),
    [
        ("not [valid toml", arcana.error_code.parse_error),
        ('[meta]\nname = "Invalid Book"', arcana.error_code.parse_error),
        ('[meta]\nschema_version = "2.0"', arcana.error_code.unsupported_version),
    ],
)
def test_load_failures(tmp_path: Path, text: str, code: arcana.error_code) -> None:
    path = tmp_path / "invalid-book.toml"
    path.write_text(text)

    with pytest.raises(esoterica.commentary_error) as excinfo:
        esoterica.load_commentary(path)

    assert excinfo.value.code == code
    assert "invalid-book.toml" in excinfo.value.message
    assert str(excinfo.value) == excinfo.value.message
    assert not isinstance(excinfo.value, arcana.deck_error)


def test_a_missing_file_is_not_found(tmp_path: Path) -> None:
    with pytest.raises(esoterica.commentary_error) as excinfo:
        esoterica.load_commentary(tmp_path / "missing.toml")

    assert excinfo.value.code == arcana.error_code.not_found


def test_registry_lookups() -> None:
    assert esoterica.is_registered_passage("reversed.advice.timing")
    assert not esoterica.is_registered_passage("reversed.reversed.text")
    assert esoterica.is_registered_correspondence("element")
    assert not esoterica.is_registered_correspondence("x_numerology")
