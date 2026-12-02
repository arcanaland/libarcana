// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "seating.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace arcana::data
{

namespace
{

struct reseating
{
    std::string_view first;
    std::string_view second;

    // Standard major numbers exchanged between the two
    std::array<std::pair<int, int>, 1> exchanges;
};

constexpr std::array known_pairs{
    reseating{
        .first = "land.arcana/pattern/rider-waite-smith",
        .second = "land.arcana/pattern/tarot-de-marseille",
        .exchanges = {{{8, 11}}},
    },
};

card_id reseat(reseating const& pair, card_id const& id)
{
    if (id.cls != card_class::standard_major)
        return id;

    for (auto const& [one, other] : pair.exchanges)
    {
        if (id.number == one)
            return card_id::standard_major(other);
        if (id.number == other)
            return card_id::standard_major(one);
    }

    return id;
}

}  // namespace

seat seat_card(
    card_id const& written_at, std::string_view source_pattern, std::string_view deck_pattern
)
{
    if (source_pattern.empty() || deck_pattern.empty())
        return {.at = written_at, .outcome = seating_outcome::undeclared};

    if (source_pattern == deck_pattern)
        return {.at = written_at, .outcome = seating_outcome::agree};

    auto const* const pair = std::ranges::find_if(
        known_pairs,
        [&](reseating const& known)
        {
            return (known.first == source_pattern && known.second == deck_pattern) ||
                   (known.first == deck_pattern && known.second == source_pattern);
        }
    );

    if (pair == known_pairs.end())
        return {.at = written_at, .outcome = seating_outcome::unknown_pair};

    return {.at = reseat(*pair, written_at), .outcome = seating_outcome::reseated};
}

}  // namespace arcana::data
