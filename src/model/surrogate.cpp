// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/surrogate.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace arcana
{

namespace
{

// #rrggbb
constexpr std::size_t color_length = 7;

std::optional<std::uint8_t> lower_hex_digit(char c) noexcept
{
    constexpr std::string_view digits = "0123456789abcdef";

    auto const value = digits.find(c);
    if (value == std::string_view::npos)
        return std::nullopt;

    return static_cast<std::uint8_t>(value);
}

}  // namespace

std::string rgb8::to_hex() const
{
    return std::format("#{:02x}{:02x}{:02x}", r, g, b);
}

std::optional<rgb8> rgb8::from_hex(std::string_view text)
{
    if (text.size() != color_length || text.front() != '#')
        return std::nullopt;

    std::array<std::uint8_t, 3> channels{};
    for (std::size_t i = 0; i < channels.size(); ++i)
    {
        auto const high = lower_hex_digit(text[1 + (2 * i)]);
        auto const low = lower_hex_digit(text[2 + (2 * i)]);
        if (!high || !low)
            return std::nullopt;

        channels.at(i) = static_cast<std::uint8_t>((*high << 4U) | *low);
    }

    return rgb8{.r = channels[0], .g = channels[1], .b = channels[2]};
}

}  // namespace arcana
