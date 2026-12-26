// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/validation.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <tuple>

namespace arcana::validation
{

using rule_key = std::tuple<specification, std::string_view>;

[[nodiscard]] constexpr rule_key key_of_rule(rule const& r) noexcept
{
    return {r.spec, r.code};
}

// Every specification's rules as one table. Pass them in enumerator order.
template <std::size_t... N>
[[nodiscard]] constexpr auto join_tables(std::array<rule, N> const&... tables)
{
    std::array<rule, (N + ...)> joined{};
    auto to = joined.begin();
    ((to = std::ranges::copy(tables, to).out), ...);
    return joined;
}

}  // namespace arcana::validation
