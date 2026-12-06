// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include "histogram.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace arcana::palette
{

struct kmeans_options
{
    // Clusters wanted, at least 1
    std::size_t k = 1;

    // For splitmix64, which draws the k-means++ seeds
    std::uint64_t seed = 0;

    // Lloyd iterations stop here if assignments are still changing; at least 1
    int max_iterations = 0;
};

// Weighted k-means in OKLab: k-means++ seeding from the heaviest color, then
// Lloyd iterations. Each cluster comes back as its centroid's nearest sRGB
// color with the summed weight of its colors, in seeding order. Fewer than k
// when the colors run out. A pure function of its input on every platform.
[[nodiscard]] std::vector<swatch> kmeans(std::span<swatch const> colors, kmeans_options options);

}  // namespace arcana::palette
