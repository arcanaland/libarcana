// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/color.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace arcana::palette
{

// A color and how many source pixels it stands for
struct swatch
{
    rgb8 color;
    std::uint64_t weight = 0;

    friend bool operator==(swatch const&, swatch const&) = default;
};

// 8-bit sRGB RGBA, straight alpha, dense rows, top first.
// The caller checks that bytes holds width * height pixels.
struct rgba_view
{
    std::span<std::byte const> bytes;
    std::size_t width = 0;
    std::size_t height = 0;
};

struct histogram_options
{
    // Box-filter down so the longer side is at most this
    std::size_t max_side = 0;

    // Pixels below this alpha are not counted
    std::byte min_alpha{0};
};

// The counted pixels' colors, unique and ascending, after downsampling.
// A downsampled pixel averages its counted source pixels in code values and
// weighs as many as it averaged.
[[nodiscard]] std::vector<swatch> histogram(rgba_view image, histogram_options options);

// Unique colors ascending, weights summed
[[nodiscard]] std::vector<swatch> tallied(std::vector<swatch> swatches);

}  // namespace arcana::palette
