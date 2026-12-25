// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <optional>
#include <ranges>

namespace arcana
{

// A copy of the first element whose projection equals value
template <std::ranges::forward_range Range, typename Value, typename Projection>
[[nodiscard]] constexpr std::optional<std::ranges::range_value_t<Range>> find_by(
    Range const& range, Value const& value, Projection projection
)
{
    auto const found = std::ranges::find(range, value, projection);
    if (found == std::ranges::end(range))
        return std::nullopt;

    return *found;
}

}  // namespace arcana
