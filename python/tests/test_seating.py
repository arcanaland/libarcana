# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import arcana_tarot as arcana
import pytest

RWS = "land.arcana/pattern/rider-waite-smith"
MARSEILLE = "land.arcana/pattern/tarot-de-marseille"
THOTH = "land.arcana/pattern/thoth"


@pytest.mark.parametrize("pattern", [MARSEILLE, THOTH])
def test_a_card_moves_between_patterns(pattern: str) -> None:
    justice = arcana.card_id.standard_major(8)
    seated = arcana.seat_card(justice, from_pattern=pattern, to_pattern=RWS)

    assert seated.outcome == arcana.seating_outcome.reseated
    assert seated.at == arcana.card_id.standard_major(11)


@pytest.mark.parametrize(
    ("from_pattern", "to_pattern", "outcome"),
    [
        ("", RWS, arcana.seating_outcome.undeclared),
        (THOTH, THOTH, arcana.seating_outcome.agree),
        (THOTH, MARSEILLE, arcana.seating_outcome.reseated),
        (RWS, "example.cups/pattern/courtly", arcana.seating_outcome.unknown_pair),
    ],
)
def test_a_card_stays_put(
    from_pattern: str, to_pattern: str, outcome: arcana.seating_outcome
) -> None:
    justice = arcana.card_id.standard_major(8)
    seated = arcana.seat_card(justice, from_pattern, to_pattern)

    assert seated.outcome == outcome
    assert seated.at == justice
