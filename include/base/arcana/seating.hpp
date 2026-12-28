// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card_id.hpp>

#include <cstdint>
#include <string_view>

namespace arcana
{

enum class seating_outcome : std::uint8_t
{
    // One pattern or both is empty
    undeclared,

    // Both patterns are the same.
    agree,

    // We know both patterns so it was reseated (if necessary)
    reseated,

    // The patterns differ but we don't know one of them
    unknown_pair,
};

struct seat
{
    card_id at;
    seating_outcome outcome = seating_outcome::undeclared;
};

// Where to seat a major arcana ID between patterns.
//
// e.g. Justice is 11 in land.arcana/pattern/rider-waite-smith and 8 in
// land.arcana/pattern/tarot-de-marseille
//
// An empty pattern means that document declares none
[[nodiscard]] seat seat_card(
    card_id const& id, std::string_view from_pattern, std::string_view to_pattern
);

}  // namespace arcana
