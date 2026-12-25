// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <utility>

namespace arcana::detail
{

template <typename E, std::size_t N>
using vocabulary = std::array<std::pair<std::string_view, E>, N>;

// The enumerator a token names, or fallback for a token it does not know
template <typename E, std::size_t N>
[[nodiscard]] constexpr E from_token(
    vocabulary<E, N> const& known, std::string_view token, E fallback
)
{
    auto const found = std::ranges::find(known, token, &std::pair<std::string_view, E>::first);

    return found == known.end() ? fallback : found->second;
}

}  // namespace arcana::detail
