// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace arcana
{

// One sRGB color
struct rgb8
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    // to #rrggbb
    [[nodiscard]] std::string to_hex() const;

    // from #rrggbb
    [[nodiscard]] static std::optional<rgb8> from_hex(std::string_view text);

    // Ordered as 0xRRGGBB
    friend auto operator<=>(rgb8 const&, rgb8 const&) = default;
};

}  // namespace arcana
