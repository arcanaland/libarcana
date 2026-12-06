// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/surrogate.hpp>

#include <array>
#include <cstdint>

// Only + - * / here: libm differs across platforms and the output must not.
namespace arcana::detail
{

struct oklab
{
    double l = 0.0;
    double a = 0.0;
    double b = 0.0;

    friend bool operator==(oklab const&, oklab const&) = default;
};

// sRGB code to linear light
[[nodiscard]] std::array<double, 256> const& srgb_to_linear_table() noexcept;

// For value in [0, 1]
[[nodiscard]] double cube_root(double value) noexcept;

// Closest code to a linear value, ties to the lower
[[nodiscard]] std::uint8_t linear_to_srgb(double linear) noexcept;

[[nodiscard]] oklab to_oklab(rgb8 color) noexcept;

// Clamped to the sRGB gamut
[[nodiscard]] rgb8 to_rgb8(oklab color) noexcept;

}  // namespace arcana::detail
