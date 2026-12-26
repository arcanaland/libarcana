# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

from collections import Counter
from pathlib import Path

import pytest

import arcana_tarot as at


def validate_fixture(fixtures_dir: Path, relative: str) -> list[at.diagnostic]:
    return at.validate(at.load_deck(fixtures_dir / relative))


def validation_fixtures(fixtures_dir: Path) -> list[Path]:
    found = sorted(p.parent for p in (fixtures_dir / "validation").glob("*/*/deck.toml"))
    assert found
    return found


def test_a_valid_deck_validates_to_nothing(fixtures_dir: Path) -> None:
    assert validate_fixture(fixtures_dir, "validation/backs/backs-valid") == []


def test_card_references_report_codes_cards_and_keys(fixtures_dir: Path) -> None:
    found = validate_fixture(fixtures_dir, "validation/ids/card-references-error")

    assert [d.code for d in found] == ["bad-cards-table-key", "non-canonical-card-reference"]
    assert [d.card for d in found] == ["major_arcana.6", "minor_arcana.Pentacles.page"]
    assert [d.key for d in found] == ['cards."major_arcana.6"', "excluded_cards.cards"]
    assert all(d.level == at.severity.error for d in found)
    assert all(d.path is None for d in found)
    assert "is not a card reference" in found[0].message


def test_a_finding_about_a_file_carries_its_path(fixtures_dir: Path) -> None:
    found = validate_fixture(fixtures_dir, "validation/ids/custom-names-error")

    assert isinstance(found[3].path, Path)
    assert found[3].path.as_posix() == "h1200/major_arcana/Morning.png"
    assert isinstance(found[4].path, Path)
    assert found[4].path.as_posix() == "h1200/minor_arcana/stars/Knave.png"
    assert found[3].key is None


def test_every_fired_code_resolves_to_a_checked_rule(fixtures_dir: Path) -> None:
    fired = 0
    for deck_dir in validation_fixtures(fixtures_dir):
        for d in at.validate(at.load_deck(deck_dir)):
            fired += 1
            assert isinstance(d.code, str)
            found = at.find_rule(d.code)
            assert found is not None, d.code
            assert found.code == d.code
            assert at.state_of(d.code) == at.rule_state.checked
    assert fired > 0


def test_severity_is_ordered(fixtures_dir: Path) -> None:
    assert at.severity.pedantic < at.severity.info < at.severity.warning < at.severity.error

    found = validate_fixture(fixtures_dir, "validation/ids/identifier-shape-error")
    levels = {d.level for d in found}
    assert at.severity.warning in levels
    assert at.severity.error in levels

    errors = [d for d in found if d.level >= at.severity.error]
    assert errors
    assert all(d.level == at.severity.error for d in errors)
    assert len(errors) < len(found)


def test_the_catalogue_is_sorted_and_every_rule_has_a_state() -> None:
    catalogue = at.rules()
    assert catalogue

    codes = [r.code for r in catalogue]
    assert codes == sorted(codes)
    assert len(set(codes)) == len(codes)

    states = Counter(at.state_of(code) for code in codes)
    assert None not in states
    assert set(states) == {at.rule_state.checked, at.rule_state.pending, at.rule_state.deferred}
    assert sum(states.values()) == len(catalogue)

    for r in catalogue:
        assert isinstance(r.default_level, at.severity)
        assert isinstance(r.needs, at.phase)
        assert r.area
        assert r.explanation
        assert r.experimental is False


def test_every_library_phase_rule_is_deferred() -> None:
    # validate() never runs the library phase, so a checked one would overstate coverage
    library = [r for r in at.rules() if r.needs == at.phase.library]
    assert library
    assert all(at.state_of(r.code) == at.rule_state.deferred for r in library)


def test_an_unknown_code_resolves_to_nothing() -> None:
    assert at.find_rule("no-such-code") is None
    assert at.state_of("no-such-code") is None


def test_rule_table_rules_cite_the_rule_table() -> None:
    found = at.find_rule("bad-cards-table-key")
    assert found is not None

    cited = [(s.schema_major, s.anchor) for s in found.citations()]
    assert cited == [
        (2, "312-card-references-and-the-variant-suffix"),
        (2, "43-cards"),
        (2, "104-validation-rules"),
    ]

    url = at.spec_url(found.citations()[-1])
    assert url.startswith("https://")
    assert url.endswith("#104-validation-rules")


def test_every_rule_applies_to_a_range_of_schema_majors() -> None:
    for r in at.rules():
        assert 1 <= r.applies_to.min <= r.applies_to.max <= 2, r.code


def test_applies_to_is_not_derivable_from_citations() -> None:
    found = at.find_rule("aspect-ratio-mismatch")
    assert found is not None

    assert {s.schema_major for s in found.citations()} == {2}
    assert (found.applies_to.min, found.applies_to.max) == (1, 2)
    assert repr(found.applies_to) == "<schema_range 1-2>"


def test_a_v2_only_rule_does_not_apply_to_v1() -> None:
    found = at.find_rule("bad-cards-table-key")
    assert found is not None

    assert (found.applies_to.min, found.applies_to.max) == (2, 2)
    assert not found.applies_to.contains(1)
    assert found.applies_to.contains(2)
    assert repr(found.applies_to) == "<schema_range 2-2>"


def test_spec_revision_is_empty_for_an_unpinned_major() -> None:
    assert at.spec_revision(2)
    assert at.spec_revision(9) == ""


def test_spec_pins_lists_each_pinned_major_with_its_label() -> None:
    pins = at.spec_pins()

    assert [(p.schema_major, p.label) for p in pins] == [(1, "v1.0"), (2, "v2.0-rc.2")]
    for pin in pins:
        assert pin.revision == at.spec_revision(pin.schema_major)
        assert len(pin.revision) == 40


def test_spec_lookups_default_to_the_deck_specification() -> None:
    code = "bad-cards-table-key"

    found = at.find_rule(code, spec=at.specification.deck)
    assert found is not None
    assert found.code == code
    assert at.state_of(code, spec=at.specification.deck) == at.state_of(code)
    assert at.spec_revision(2, spec=at.specification.deck, schema_minor=0) == at.spec_revision(2)
    assert at.spec_revision(2, schema_minor=1) == ""


def test_rules_can_be_limited_to_one_specification() -> None:
    every = [r.code for r in at.rules()]

    assert [r.code for r in at.rules(spec=None)] == every
    assert [r.code for r in at.rules(at.specification.deck)] == every


@pytest.mark.parametrize("spec", [at.specification.esoterica, at.specification.spread])
def test_an_unpinned_specification_has_no_rules_or_text(spec: at.specification) -> None:
    assert at.rules(spec) == []
    assert at.find_rule("bad-cards-table-key", spec=spec) is None
    assert at.state_of("bad-cards-table-key", spec=spec) is None
    assert at.spec_revision(1, spec=spec) == ""


def test_everything_is_a_deck_text_at_minor_zero(fixtures_dir: Path) -> None:
    for r in at.rules():
        assert (r.spec, r.since_minor) == (at.specification.deck, 0)
        for s in r.citations():
            assert (s.spec, s.schema_minor) == (at.specification.deck, 0)

    for pin in at.spec_pins():
        assert (pin.spec, pin.schema_minor) == (at.specification.deck, 0)

    found = validate_fixture(fixtures_dir, "validation/ids/card-references-error")
    assert found
    assert all(d.spec == at.specification.deck for d in found)


def test_a_pin_repr_names_the_specification_and_version() -> None:
    assert [repr(p) for p in at.spec_pins()] == [
        "<spec_pin deck 1.0 v1.0>",
        "<spec_pin deck 2.0 v2.0-rc.2>",
    ]


def test_catalogue_types_are_read_only(fixtures_dir: Path) -> None:
    for cls in (at.diagnostic, at.rule, at.schema_range, at.spec_pin, at.spec_section):
        with pytest.raises(TypeError):
            cls()

    found = validate_fixture(fixtures_dir, "validation/ids/card-references-error")
    with pytest.raises(AttributeError):
        found[0].code = "something-else"  # ty: ignore[invalid-assignment]
    with pytest.raises(AttributeError):
        found[0].level = at.severity.info  # ty: ignore[invalid-assignment]

    with pytest.raises(AttributeError):
        at.rules()[0].code = "something-else"  # ty: ignore[invalid-assignment]


def test_reprs_name_the_code_and_level(fixtures_dir: Path) -> None:
    found = validate_fixture(fixtures_dir, "validation/ids/card-references-error")
    assert repr(found[0]) == (
        '<diagnostic bad-cards-table-key error card=major_arcana.6 key=cards."major_arcana.6">'
    )

    found_rule = at.find_rule("bad-cards-table-key")
    assert repr(found_rule) == "<rule bad-cards-table-key error>"
