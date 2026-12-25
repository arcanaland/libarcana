# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

from pathlib import Path

import arcana_tarot as arcana
import pytest

from conftest import PNG_HEADER, write_v2_deck


def test_all_is_exactly_the_public_names_of_core() -> None:
    public = {name for name in dir(arcana._core) if not name.startswith("_")}
    public.remove("esoterica")
    assert set(arcana.__all__) == public | {"__version__"}
    assert len(arcana.__all__) == len(set(arcana.__all__))


# --- [deck] -------------------------------------------------------------------


@pytest.fixture
def full_metadata(tmp_path: Path) -> arcana.deck_metadata:
    """A deck declaring every [deck] key the v2 model added."""
    return arcana.load_deck(
        write_v2_deck(
            tmp_path,
            manifest="""
pips = "emblematic"
default_language = "fr"
metadata_language = "de"
artwork_language = ["fr-1694acad", "la"]
card_size_mm = [61.0, 113.5]
packager = "Pixie Harris"
license_files = ["LICENSE", "LICENSE-art"]
copyright = "(c) 1760 Nicolas Conver"
rights_status = "public-domain"
redistribution = "full"
derivation = "none"
published_date = "1760"
related = [
    { rel = "surrogate_for", target = "example.standard/deck/standard-tarot", title = "Standard Tarot" },
    { rel = "companion", target = "example.cups/deck/cups-tarot" },
]
links = [
    { rel = "homepage", url = "https://example.net/", title = "Home" },
    { rel = "x_forum", url = "https://forum.example.net/" },
]

[deck.product_ids]
isbn = "978-3-16-148410-0"
x_shop = "SKU-1"
""",
        )
    ).metadata


def test_every_new_deck_key_reaches_python(full_metadata: arcana.deck_metadata) -> None:
    m = full_metadata

    assert m.pips == arcana.pip_style.emblematic
    assert m.default_language == "fr"
    assert m.metadata_language == "de"
    assert m.artwork_language == ["fr-1694acad", "la"]

    assert isinstance(m.card_size_mm, arcana.card_size)
    assert (m.card_size_mm.width, m.card_size_mm.height) == (61.0, 113.5)
    assert m.card_size_mm == m.card_size_mm
    assert m.card_size_mm != arcana.card_size()

    assert m.packager == "Pixie Harris"
    assert m.license_files == ["LICENSE", "LICENSE-art"]
    assert m.copyright == "(c) 1760 Nicolas Conver"
    assert m.rights_status == "public-domain"
    assert m.redistribution == arcana.sharing_terms.full
    assert m.derivation == arcana.sharing_terms.none
    assert m.published_date == "1760"


def test_related(full_metadata: arcana.deck_metadata) -> None:
    surrogate, companion = full_metadata.related

    assert isinstance(surrogate, arcana.deck_relation)
    assert surrogate.rel == arcana.deck_rel.surrogate_for
    assert surrogate.rel_name == "surrogate_for"
    assert surrogate.target == "example.standard/deck/standard-tarot"
    assert surrogate.title == "Standard Tarot"
    assert arcana.recognition(surrogate.rel) == arcana.relation_recognition.recognized

    assert companion.rel == arcana.deck_rel.companion
    assert companion.title is None
    assert arcana.recognition(rel=companion.rel) == arcana.relation_recognition.advisory

    assert surrogate == surrogate
    assert surrogate != companion

    # The whole registry, so every enumerator is read once
    assert arcana.recognition(arcana.deck_rel.expands) == arcana.relation_recognition.recognized
    for rel in (arcana.deck_rel.pattern, arcana.deck_rel.other):
        assert arcana.recognition(rel) == arcana.relation_recognition.advisory


def test_links(full_metadata: arcana.deck_metadata) -> None:
    home, forum = full_metadata.links

    assert isinstance(home, arcana.deck_link)
    assert home.rel == arcana.link_rel.homepage
    assert home.rel_name == "homepage"
    assert home.url == "https://example.net/"
    assert home.title == "Home"

    # An unregistered rel keeps its token
    assert forum.rel == arcana.link_rel.other
    assert forum.rel_name == "x_forum"
    assert forum.title is None

    assert home == home
    assert home != forum


def test_product_ids(full_metadata: arcana.deck_metadata) -> None:
    isbn, shop = full_metadata.product_ids

    assert isinstance(isbn, arcana.product_id)
    assert isbn.scheme == arcana.product_scheme.isbn
    assert isbn.scheme_name == "isbn"
    assert isbn.value == "978-3-16-148410-0"

    assert shop.scheme == arcana.product_scheme.other
    assert shop.scheme_name == "x_shop"
    assert shop.value == "SKU-1"

    assert isbn == isbn
    assert isbn != shop


def test_effective_metadata_language(tmp_path: Path) -> None:
    def language(manifest: str, name: str) -> str:
        deck = arcana.load_deck(write_v2_deck(tmp_path, name, manifest=manifest))
        return arcana.effective_metadata_language(metadata=deck.metadata)

    assert language("", "bare") == "en"
    assert language('default_language = "fr"', "default") == "fr"
    assert language('default_language = "fr"\nmetadata_language = "de"', "both") == "de"


def test_a_deck_declaring_none_of_the_keys(tmp_path: Path) -> None:
    deck = arcana.load_deck(write_v2_deck(tmp_path))
    m = deck.metadata

    assert m.related == []
    assert m.pips == arcana.pip_style.unstated
    assert m.default_language is None
    assert m.metadata_language is None
    assert m.artwork_language == []
    assert m.card_size_mm is None
    assert m.packager is None
    assert m.license_files == []
    assert m.copyright is None
    assert m.rights_status is None
    assert m.redistribution == arcana.sharing_terms.unstated
    assert m.derivation == arcana.sharing_terms.unstated
    assert m.published_date is None
    assert m.product_ids == []
    assert m.links == []

    assert deck.strings is None
    assert deck.minor_arcana_name_template is None


def test_every_enumerator_is_bound() -> None:
    expected = {
        arcana.pip_style: ["unstated", "scenic", "emblematic"],
        arcana.sharing_terms: ["unstated", "full", "surrogate", "none"],
        arcana.link_rel: ["homepage", "buy", "artist", "publisher", "source", "other"],
        arcana.deck_rel: ["pattern", "surrogate_for", "expands", "companion", "other"],
        arcana.relation_recognition: ["advisory", "recognized"],
        arcana.product_scheme: ["isbn", "gtin", "publisher_sku", "other"],
        arcana.name_source: ["unstated", "booklet", "packaging", "publisher", "packager", "other"],
        arcana.oars_level: ["none", "mild", "moderate", "intense"],
        arcana.oars_attribute: [info.key for info in arcana.oars_attributes],
    }

    for enum, names in expected.items():
        assert [e.name for e in enum] == names


# --- [strings] ----------------------------------------------------------------


def test_strings(tmp_path: Path) -> None:
    deck = arcana.load_deck(
        write_v2_deck(
            tmp_path,
            manifest="""
[strings]
source = "The 1760 booklet"
license = "CC0-1.0"
license_files = ["LICENSE-strings"]
copyright = "(c) 2026 Dr. Frieda Smith"
rights_status = "copyrighted"
attribution = "Translated by Dr. Frieda Smith"

[strings.origin]
"iptc-dst" = "humanEdits"
""",
        )
    )

    terms = deck.strings
    assert isinstance(terms, arcana.string_terms)
    assert terms.source == "The 1760 booklet"
    assert [(o.system, o.term) for o in terms.origin] == [("iptc-dst", "humanEdits")]
    assert terms.license == "CC0-1.0"
    assert terms.license_files == ["LICENSE-strings"]
    assert terms.copyright == "(c) 2026 Dr. Frieda Smith"
    assert terms.rights_status == "copyrighted"
    assert terms.attribution == "Translated by Dr. Frieda Smith"

    assert terms == deck.strings
    assert terms != arcana.string_terms()


# --- [ranks], [suits], [minor_arcana] -----------------------------------------


def test_ranks_suits_and_the_minor_template(tmp_path: Path) -> None:
    deck = arcana.load_deck(
        write_v2_deck(
            tmp_path,
            manifest="""
[minor_arcana]
name_template = "{rank} de {suit}"

[suits.cups]
name = "Coupe"
name_template = "{rank} des {suit}"

[ranks.page]
name = "Valet"
""",
        )
    )

    ranks = deck.ranks
    assert type(ranks) is list
    assert all(isinstance(r, arcana.rank_info) for r in ranks)

    by_key = {r.key: r for r in ranks}
    page = by_key["page"]
    assert page.name == "Valet"
    assert isinstance(page.declared, arcana.rank_declaration)
    assert page.declared.name == "Valet"
    assert by_key["ace"].declared.name is None

    suits = {s.key: s for s in deck.suits}
    cups = suits["cups"].declared
    assert isinstance(cups, arcana.suit_declaration)
    assert cups.name == "Coupe"
    assert cups.name_template == "{rank} des {suit}"
    assert suits["wands"].declared.name is None
    assert suits["wands"].declared.name_template is None

    assert deck.minor_arcana_name_template == "{rank} de {suit}"


# --- [cards] ------------------------------------------------------------------


@pytest.fixture
def declared_deck(tmp_path: Path) -> arcana.deck:
    return arcana.load_deck(
        write_v2_deck(
            tmp_path,
            manifest="""
[cards."major_arcana.00"]
unnumbered = true
position = 0
default_variant = "gilded"
name = "Le Mat"
alt_text = "A wanderer with a stick."
inscription = "LE MAT"
artwork_language = ["fr"]
image = "h1200/major_arcana/00.png"

[cards."major_arcana.13"]
unnamed = true
number = "XIII"
supplied_name = { text = "La Mort", lang = "fr", source = "booklet" }

[cards."major_arcana.06"]
supplied_name = { text = "L'Amoureux", source = "x_museum" }

[cards."major_arcana.00:gilded"]
name = "Le Mat, gilded"
inscription = ["LE", "MAT"]
""",
            files={
                "h1200/major_arcana/00.png": PNG_HEADER,
                "h1200/major_arcana/00.gilded.png": PNG_HEADER,
            },
        )
    )


def _major(deck: arcana.deck, number: int) -> arcana.card:
    found = deck.find_card(arcana.card_id.standard_major(number))
    assert found is not None
    return found


def test_a_card_declaration_is_an_artwork_declaration(declared_deck: arcana.deck) -> None:
    declared = _major(declared_deck, 0).declared

    assert isinstance(declared, arcana.card_declaration)
    assert isinstance(declared, arcana.artwork_declaration)

    assert declared.position == 0
    assert declared.default_variant == "gilded"

    assert declared.name == "Le Mat"
    assert declared.alt_text == "A wanderer with a stick."
    assert declared.number is None
    assert declared.unnumbered is True
    assert declared.unnamed is False
    assert declared.supplied is None
    assert declared.inscription == ["LE MAT"]
    assert declared.artwork_language == ["fr"]
    assert declared.image == "h1200/major_arcana/00.png"


def test_supplied_names(declared_deck: arcana.deck) -> None:
    death = _major(declared_deck, 13).declared
    assert death.unnamed is True
    assert death.number == "XIII"

    supplied = death.supplied
    assert isinstance(supplied, arcana.supplied_name)
    assert supplied.text == "La Mort"
    assert supplied.lang == "fr"
    assert supplied.source == arcana.name_source.booklet
    assert supplied.source_name == "booklet"

    other = _major(declared_deck, 6).declared.supplied
    assert other is not None
    assert other.lang is None
    assert other.source == arcana.name_source.other
    assert other.source_name == "x_museum"

    assert supplied == supplied
    assert supplied != other


def test_an_undeclared_card(declared_deck: arcana.deck) -> None:
    declared = _major(declared_deck, 1).declared
    assert declared == arcana.card_declaration()
    assert declared != _major(declared_deck, 0).declared


def test_a_variant_declaration_is_not_a_card_declaration(declared_deck: arcana.deck) -> None:
    (gilded,) = _major(declared_deck, 0).variants
    declared = gilded.declared

    assert isinstance(declared, arcana.artwork_declaration)
    assert not isinstance(declared, arcana.card_declaration)
    assert declared.name == "Le Mat, gilded"
    assert declared.inscription == ["LE", "MAT"]

    assert declared == declared
    assert declared != arcana.artwork_declaration()


# --- [card_backs] -------------------------------------------------------------


def test_card_back_declarations(tmp_path: Path) -> None:
    deck = arcana.load_deck(
        write_v2_deck(
            tmp_path,
            manifest="""
[card_backs.designs.yes]
name = "Symmetric"
alt_text = "A rose window."
inscription = "CONVER"
artwork_language = ["fr"]
reversible = true

[card_backs.designs.no]
reversible = false

[card_backs.designs.unstated]
name = "Unstated"
""",
            files={
                "card_backs/yes.png": PNG_HEADER,
                "card_backs/no.png": PNG_HEADER,
                "card_backs/unstated.png": PNG_HEADER,
            },
        )
    )

    backs = {back.id: back.declaration for back in deck.card_backs}

    yes = backs["yes"]
    assert isinstance(yes, arcana.card_back_declaration)
    assert yes.reversible is True
    assert yes.name == "Symmetric"
    assert yes.alt_text == "A rose window."
    assert yes.inscription == ["CONVER"]
    assert yes.artwork_language == ["fr"]
    assert yes.image is None

    assert backs["no"].reversible is False
    assert backs["unstated"].reversible is None
    assert backs["unstated"].inscription == []

    assert yes == yes
    assert yes != backs["no"]


# --- 1.0 ----------------------------------------------------------------------


def test_a_1_0_deck_gives_every_new_member_its_default(alt_root: Path) -> None:
    deck = arcana.load_deck(alt_root / "deck-two")
    m = deck.metadata

    assert m.website is None
    assert m.links == []
    assert m.related == []
    assert m.pips == arcana.pip_style.unstated
    assert m.default_language is None
    assert m.metadata_language is None
    assert m.artwork_language == []
    assert m.card_size_mm is None
    assert m.packager is None
    assert m.license_files == []
    assert m.copyright is None
    assert m.rights_status is None
    assert m.redistribution == arcana.sharing_terms.unstated
    assert m.derivation == arcana.sharing_terms.unstated
    assert m.published_date is None
    assert m.product_ids == []

    assert deck.strings is None
    assert deck.minor_arcana_name_template is None
    assert all(r.declared.name is None for r in deck.ranks)
    assert all(s.declared.name is None for s in deck.suits)
    assert all(c.declared == arcana.card_declaration() for c in deck.cards)
    assert all(b.declaration == arcana.card_back_declaration() for b in deck.card_backs)


# --- content_rating -----------------------------------------------------------


def rights_row(cr: arcana.content_ratings) -> str:
    if cr.oars is None:
        return "Not declared"
    if all(level is None for _, level in cr.oars.items()):
        return "Reviewed, nothing to describe"
    return ", ".join(f"{a.name}: {level.name}" for a, level in cr.oars.items() if level is not None)


def rating_of(tmp_path: Path, manifest: str) -> arcana.content_ratings:
    return arcana.load_deck(write_v2_deck(tmp_path, manifest=manifest)).metadata.content_rating


def test_the_rights_row_has_three_arms(tmp_path: Path) -> None:
    assert rights_row(rating_of(tmp_path / "absent", "")) == "Not declared"
    assert (
        rights_row(rating_of(tmp_path / "reviewed", 'content_rating = { "oars-1.1" = { artwork_complete = true } }'))
        == "Reviewed, nothing to describe"
    )
    assert (
        rights_row(
            rating_of(
                tmp_path / "rated",
                """
[deck.content_rating."oars-1.1"]
violence_cartoon = "mild"
sex_nudity = "moderate"
""",
            )
        )
        == "sex_nudity: moderate, violence_cartoon: mild"
    )


def test_the_library_filter_orders_levels(tmp_path: Path) -> None:
    cr = rating_of(tmp_path, '[deck.content_rating."oars-1.1"]\nsex_nudity = "moderate"')

    hide = cr.oars is not None and cr.oars.sex_nudity is not None and cr.oars.sex_nudity > arcana.oars_level.mild
    assert hide
    assert arcana.oars_level.none < arcana.oars_level.mild < arcana.oars_level.intense


def test_oars_rating_lookups_agree(tmp_path: Path) -> None:
    cr = rating_of(
        tmp_path,
        """
[deck.content_rating."oars-1.1"]
artwork_complete = false
drugs_alcohol = "intense"
x_spiders = "mild"

[deck.content_rating."x-other"]
gore = "high"
""",
    )
    oars = cr.oars
    assert oars is not None
    assert oars.artwork_complete is False
    assert oars[arcana.oars_attribute.drugs_alcohol] == oars.drugs_alcohol == arcana.oars_level.intense
    assert oars[arcana.oars_attribute.sex_nudity] is None
    assert [(d.key, d.value) for d in oars.untyped] == [("x_spiders", "mild")]

    items = oars.items()
    assert len(items) == 23
    assert [a for a, _ in items] == [info.attribute for info in arcana.oars_attributes]
    for attribute, level in items:
        assert oars[attribute] == level == getattr(oars, attribute.name)

    assert [s.name for s in cr.other] == ["x-other"]
    assert cr.other[0].artwork_complete is None
    assert [(d.key, d.value) for d in cr.other[0].descriptors] == [("gore", "high")]


def test_the_attribute_table() -> None:
    table = arcana.oars_attributes
    assert isinstance(table, tuple)
    assert len(table) == 23
    for i, info in enumerate(table):
        assert info.attribute.value == i
        assert info.attribute.name == info.key
        assert info.oars_id == info.key.replace("_", "-")
    assert {info.key for info in table if not info.applies_to_decks} == {
        "social_chat",
        "social_audio",
        "social_contacts",
        "social_info",
        "social_location",
        "money_purchasing",
        "money_advertising",
    }


def test_content_ratings_is_falsy_when_nothing_is_declared(tmp_path: Path) -> None:
    assert not rating_of(tmp_path / "absent", "")
    assert not arcana.content_ratings()
    assert rating_of(tmp_path / "empty-oars", 'content_rating = { "oars-1.1" = {} }')


def test_artwork_and_back_ratings_reach_python(tmp_path: Path) -> None:
    deck = arcana.load_deck(
        write_v2_deck(
            tmp_path,
            manifest="""
[cards."major_arcana.06".content_rating."oars-1.1"]
sex_nudity = "mild"

[cards."major_arcana.06:nude".content_rating."oars-1.1"]
sex_nudity = "moderate"

[card_backs.designs.classic]
image = "backs/classic.png"
content_rating = { "x-other" = { gore = "none" } }
""",
            files={"scalable/major_arcana/06.nude.svg": "<svg/>", "backs/classic.png": PNG_HEADER},
        )
    )

    lovers = next(c for c in deck.cards if c.canonical_id() == "major_arcana.06")
    assert lovers.declared.content_rating.oars.sex_nudity == arcana.oars_level.mild  # ty: ignore[missing-union-attribute]
    nude = next(v for v in lovers.variants if v.key == "nude")
    assert nude.declared.content_rating.oars.sex_nudity == arcana.oars_level.moderate  # ty: ignore[missing-union-attribute]

    (back,) = deck.card_backs
    assert back.declaration.content_rating.oars is None
    assert back.declaration.content_rating.other[0].name == "x-other"
