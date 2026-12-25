// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <span>
#include <string_view>

namespace arcana::fuzz
{

[[nodiscard]] inline std::string_view text_of(std::span<std::byte const> input) noexcept
{
    return {reinterpret_cast<char const*>(input.data()), input.size()};
}

}  // namespace arcana::fuzz
