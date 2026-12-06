// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/color.hpp>

#include <cstdint>

namespace arcana::palette
{

struct oklab
{
    double l = 0.0;
    double a = 0.0;
    double b = 0.0;

    friend bool operator==(oklab const&, oklab const&) = default;
};

// sRGB code to linear light in [0, 1]
[[nodiscard]] double srgb_to_linear(std::uint8_t code) noexcept;

// Nearest sRGB code to a linear value, clamped to [0, 1] first
[[nodiscard]] std::uint8_t linear_to_srgb(double linear) noexcept;

[[nodiscard]] oklab to_oklab(rgb8 color) noexcept;

// Clamped to the sRGB gamut
[[nodiscard]] rgb8 to_rgb8(oklab color) noexcept;

}  // namespace arcana::palette
