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
    // Clusters wanted
    std::size_t k = 1;

    // For splitmix64
    std::uint64_t seed = 0;

    int max_iterations = 0;
};

// Weighted k-means in OKLab:
// - k-means++ seeding from heaviest color
// - Lloyd iterations.
[[nodiscard]] std::vector<swatch> kmeans(std::span<swatch const> colors, kmeans_options options);

}  // namespace arcana::palette
