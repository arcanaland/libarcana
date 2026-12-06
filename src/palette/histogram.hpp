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

// color + how many pixels it represents
struct swatch
{
    rgb8 color;
    std::uint64_t weight = 0;

    friend bool operator==(swatch const&, swatch const&) = default;
};

// 8-bit sRGB RGBA
struct rgba_view
{
    std::span<std::byte const> bytes;
    std::size_t width = 0;
    std::size_t height = 0;
};

struct histogram_options
{
    // when downsampling
    std::size_t max_side = 0;

    // reject transparent pixels
    std::byte min_alpha{0};
};

// Count colors in patches of an image
[[nodiscard]] std::vector<swatch> histogram(rgba_view image, histogram_options options);

// Merge adjacent swatches that are the same color
[[nodiscard]] std::vector<swatch> merge_by_color(std::vector<swatch> swatches);

}  // namespace arcana::palette
