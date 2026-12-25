// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card_id.hpp>

#include <cstdint>
#include <string_view>

namespace arcana::data
{

enum class seating_outcome : std::uint8_t
{
    // One document or both declares no pattern
    undeclared,

    // Both declare the same pattern. Two assertions, not a verification
    agree,

    // A pair we know how to reseat between
    reseated,

    // The patterns differ and we don't know the pair, so make it visible
    unknown_pair,
};

struct seat
{
    card_id at;
    seating_outcome outcome = seating_outcome::undeclared;
};

// Where the deck's pattern seats the card a source wrote at written_at
//
// An empty pattern means that document declares none
[[nodiscard]] seat seat_card(
    card_id const& written_at, std::string_view source_pattern, std::string_view deck_pattern
);

}  // namespace arcana::data
