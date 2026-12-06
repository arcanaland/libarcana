// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "histogram.hpp"
#include "kmeans.hpp"

#include <arcana/surrogate.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace arcana
{

namespace
{

using palette::swatch;

constexpr std::size_t max_side = 160;
constexpr std::byte min_alpha{128};
constexpr std::uint64_t seed = 0x6172'6361'6e61'0001;
constexpr int max_iterations = 64;
constexpr std::uint64_t per_mille = 1000;

std::unexpected<error> invalid(std::string message)
{
    return std::unexpected(
        error{.code = error_code::invalid_argument, .message = std::move(message)}
    );
}

// Clusters as shares of total in thousandths, heaviest first
surrogate_file weighed(std::vector<swatch> clusters, std::uint64_t total)
{
    // Centroids can land on the same rgb8
    clusters = palette::tallied(std::move(clusters));
    std::ranges::sort(
        clusters, [](swatch const& lhs, swatch const& rhs)
        { return lhs.weight != rhs.weight ? lhs.weight > rhs.weight : lhs.color < rhs.color; }
    );

    surrogate_file result;
    for (auto const& cluster : clusters)
    {
        // Rounded half up
        auto const thousandths = ((cluster.weight * 2 * per_mille) + total) / (2 * total);
        if (thousandths == 0)
            continue;

        result.palette.push_back(cluster.color);
        result.palette_weights.push_back(
            static_cast<double>(thousandths) / static_cast<double>(per_mille)
        );
    }

    return result;
}

}  // namespace

std::expected<surrogate_file, error> surrogate_file::from_rgba(
    std::span<std::byte const> rgba, int width, int height, extract_options options
)
{
    // validate input
    if (width <= 0 || height <= 0)
        return invalid(std::format("image size {} x {} is not positive", width, height));

    if (options.max_colors < 1 || options.max_colors > max_num_colors)
        return invalid(
            std::format("max_colors {} is not in [1, {}]", options.max_colors, max_num_colors)
        );

    auto const columns = static_cast<std::size_t>(width);
    auto const rows = static_cast<std::size_t>(height);
    auto const pixel_count = rgba.size() / 4;
    if (rgba.size() % 4 != 0 || pixel_count % columns != 0 || pixel_count / columns != rows)
        return invalid(
            std::format("{} bytes is not {} x {} RGBA pixels", rgba.size(), width, height)
        );

    // valid pixels at this point
    auto const colors = palette::histogram(
        {.bytes = rgba, .width = columns, .height = rows},
        {.max_side = max_side, .min_alpha = min_alpha}
    );

    if (colors.empty())
        return surrogate_file{};

    auto clusters = palette::kmeans(
        colors, {.k = static_cast<std::size_t>(options.max_colors),
                 .seed = seed,
                 .max_iterations = max_iterations}
    );

    std::uint64_t total = 0;
    for (auto const& color : colors) total += color.weight;

    return weighed(std::move(clusters), total);
}

}  // namespace arcana
