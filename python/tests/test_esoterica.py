# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import gc
from pathlib import Path

import arcana_tarot as arcana
import arcana_tarot.esoterica as esoterica
import pytest


@pytest.fixture
def book(fixtures_dir: Path) -> esoterica.commentary:
    return esoterica.load_commentary(fixtures_dir / "esoterica" / "full.toml")


def fool_of(book: esoterica.commentary) -> esoterica.entry_content:
    entry = book.find_card(arcana.card_id.standard_major(0))
    assert entry is not None
    return entry.content


def test_all_is_exactly_the_public_names_of_the_submodule() -> None:
    public = {name for name in dir(arcana._core.esoterica) if not name.startswith("_")}
    assert set(esoterica.__all__) == public


def test_nothing_is_reexported_at_the_top_level() -> None:
    # sharing_terms is the deck's, a different type
    assert set(esoterica.__all__) & set(arcana.__all__) == {"sharing_terms"}
    assert esoterica.sharing_terms is not arcana.sharing_terms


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
    assert metadata.redistribution == esoterica.sharing_terms.full
    assert metadata.derivation == esoterica.sharing_terms.none
    assert metadata.tags == ["notes", "guidebook"]
    assert esoterica.effective_language(metadata) == "en-GB"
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
    passages = {one.key: one.value for one in fool_of(book).passages}

    assert passages == {
        "text": "The Fool leaves.\n\nThe cliff stays.",
        "keywords": ["leaving", "lightness"],
        "advice.work": "Pack less.",
        "reversed.advice.timing": "Later than hoped.",
        "x_margin": "See also the Moon.",
    }
    assert list(passages)[0] == "text"


def test_symbols_and_artwork(book: esoterica.commentary) -> None:
    content = fool_of(book)
    dog, cliff = content.symbols
    (note,) = content.artwork

    assert (dog.key, dog.label, dog.artwork) == ("little_dog", "The Dog?", "example")
    assert dog.text == ["It barks.", "It follows."]
    assert (cliff.text, cliff.label, cliff.artwork) == ("Where the picture ends.", None, None)
    assert (note.key, note.label, note.text) == ("example", "In this deck", "Drawn from behind.")
    assert content.undefined_slots == ["x_audio"]


def test_correspondences_keep_their_types(book: esoterica.commentary) -> None:
    values = {one.key: one.value for one in fool_of(book).correspondences}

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
    assert [group.id.to_key() for group in book.groups] == [
        "all",
        "suits.cups",
        "arcana.major",
        "classes.court",
        "ranks.page",
        "custom.lunar",
        "land.arcana/spread/celtic-cross#challenge",
    ]

    lunar = book.find_group(esoterica.group_id(esoterica.group_family.custom, "lunar"))
    assert lunar is not None
    assert lunar.id.family == esoterica.group_family.custom
    assert lunar.id.member == "lunar"
    assert [card.to_canonical() for card in lunar.cards] == [
        "major_arcana.18",
        "minor_arcana.cups.queen",
    ]
    assert lunar.content.passages[0].value == "Read these as one."
    assert book.find_group(esoterica.group_id(esoterica.group_family.suits, "wands")) is None
    assert book.find_group(esoterica.group_id(esoterica.group_family.all)) == book.groups[0]


def test_cards(book: esoterica.commentary) -> None:
    assert [entry.id.to_canonical() for entry in book.cards] == [
        "major_arcana.00",
        "major_arcana.happy_squirrel",
        "minor_arcana.stars.comet",
    ]
    assert book.find_card(arcana.card_id.standard_major(1)) is None


def test_an_entry_outlives_its_commentary(fixtures_dir: Path) -> None:
    book = esoterica.load_commentary(fixtures_dir / "esoterica" / "full.toml")
    entry, metadata = book.cards[0], book.metadata
    del book
    gc.collect()

    assert entry.content.passages[1].value == ["leaving", "lightness"]
    assert metadata.author == "Pixie Harris"


def test_commentaries_compare_by_load(fixtures_dir: Path) -> None:
    path = fixtures_dir / "esoterica" / "minimal.toml"
    book = esoterica.load_commentary(path)

    assert book == book
    assert book != esoterica.load_commentary(path)
    assert book.path == path


def test_aggregates_construct_empty_and_take_values() -> None:
    text = esoterica.passage()
    text.key, text.value = "keywords", ["one", "two"]
    assert text.value == ["one", "two"]
    assert repr(text) == "<passage keywords>"
    assert text != esoterica.passage()

    number = esoterica.correspondence()
    number.key, number.value = "number", 7
    assert number.value == 7 and type(number.value) is int
    number.value = True
    assert number.value is True
    assert repr(number) == "<correspondence number>"

    assert repr(esoterica.symbol()) == "<symbol >"
    assert repr(esoterica.artwork_note()) == "<artwork_note >"
    assert repr(esoterica.group_id()) == "<group_id all>"
    assert esoterica.symbol() == esoterica.symbol()
    assert esoterica.artwork_note() == esoterica.artwork_note()
    assert esoterica.commentary_relation() == esoterica.commentary_relation()
    assert esoterica.card_entry() == esoterica.card_entry()
    assert esoterica.group_entry().content == esoterica.entry_content()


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
