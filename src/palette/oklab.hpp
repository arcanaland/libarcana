// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/color.hpp>

namespace arcana::palette
{

// shout out Björn
struct oklab
{
    double l = 0.0;
    double a = 0.0;
    double b = 0.0;

    [[nodiscard]] static oklab from_rgb8(rgb8 color) noexcept;

    [[nodiscard]] rgb8 to_rgb8() const noexcept;
};

}  // namespace arcana::palette
