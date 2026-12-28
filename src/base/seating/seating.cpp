// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/seating.hpp>

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

namespace arcana
{

namespace
{

// How a pattern differs from the Rider-Waite-Smith order
struct pattern_seating
{
    std::string_view pattern;

    // The two standard major numbers it exchanges
    // TODO: do we need swap minors too?
    std::optional<std::pair<int, int>> exchange;
};

constexpr std::array known_patterns{
    pattern_seating{
        .pattern = "land.arcana/pattern/rider-waite-smith",
        .exchange = std::nullopt,
    },
    pattern_seating{
        .pattern = "land.arcana/pattern/tarot-de-marseille",
        .exchange = {{8, 11}},
    },
    pattern_seating{
        .pattern = "land.arcana/pattern/thoth",
        .exchange = {{8, 11}},
    },
};

// Both to and from the Rider-Waite-Smith order, since an exchange is its own inverse
card_id reseat(pattern_seating const& seating, card_id const& id)
{
    if (!seating.exchange || id.cls != card_class::standard_major)
        return id;

    auto const [first, second] = *seating.exchange;
    if (id.number == first)
        return card_id::standard_major(second);
    if (id.number == second)
        return card_id::standard_major(first);

    return id;
}

}  // namespace

seat seat_card(card_id const& id, std::string_view from_pattern, std::string_view to_pattern)
{
    if (from_pattern.empty() || to_pattern.empty())
        return {.at = id, .outcome = seating_outcome::undeclared};

    if (from_pattern == to_pattern)
        return {.at = id, .outcome = seating_outcome::agree};

    auto const source = std::ranges::find(known_patterns, from_pattern, &pattern_seating::pattern);
    auto const target = std::ranges::find(known_patterns, to_pattern, &pattern_seating::pattern);

    if (source == known_patterns.end() || target == known_patterns.end())
        return {.at = id, .outcome = seating_outcome::unknown_pair};

    return {.at = reseat(*target, reseat(*source, id)), .outcome = seating_outcome::reseated};
}

}  // namespace arcana
