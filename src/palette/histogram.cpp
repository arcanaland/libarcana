// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "histogram.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace arcana::palette
{

namespace
{

constexpr std::size_t channels = 4;

// One output side
std::size_t scaled(std::size_t side, std::size_t longer, std::size_t max_side) noexcept
{
    if (longer <= max_side)
        return side;

    return std::max<std::size_t>(1, ((side * max_side) + (longer / 2)) / longer);
}

// The source indices [begin, end) one output index covers
std::pair<std::size_t, std::size_t> covered(
    std::size_t index, std::size_t out, std::size_t source
) noexcept
{
    return {index * source / out, (index + 1) * source / out};
}

}  // namespace

std::vector<swatch> histogram(rgba_view image, histogram_options options)
{
    auto const longer = std::max(image.width, image.height);
    auto const out_width = scaled(image.width, longer, options.max_side);
    auto const out_height = scaled(image.height, longer, options.max_side);

    std::vector<swatch> swatches;
    for (std::size_t out_row = 0; out_row < out_height; ++out_row)
    {
        auto const [row_begin, row_end] = covered(out_row, out_height, image.height);
        for (std::size_t out_column = 0; out_column < out_width; ++out_column)
        {
            auto const [column_begin, column_end] = covered(out_column, out_width, image.width);

            std::uint64_t count = 0;
            std::uint64_t red = 0;
            std::uint64_t green = 0;
            std::uint64_t blue = 0;
            for (auto row = row_begin; row < row_end; ++row)
                for (auto column = column_begin; column < column_end; ++column)
                {
                    auto const pixel =
                        image.bytes.subspan(((row * image.width) + column) * channels)
                            .first<channels>();

                    // reject transparent pixels
                    if (pixel[3] < options.min_alpha)
                        continue;

                    ++count;
                    red += std::to_integer<std::uint64_t>(pixel[0]);
                    green += std::to_integer<std::uint64_t>(pixel[1]);
                    blue += std::to_integer<std::uint64_t>(pixel[2]);
                }

            if (count == 0)
                continue;

            // Rounded half up
            auto const mean = [count](std::uint64_t sum)
            { return static_cast<std::uint8_t>((sum + (count / 2)) / count); };

            swatches.push_back(
                {.color = {.r = mean(red), .g = mean(green), .b = mean(blue)}, .weight = count}
            );
        }
    }

    return merge_by_color(std::move(swatches));
}

std::vector<swatch> merge_by_color(std::vector<swatch> swatches)
{
    std::ranges::sort(swatches, {}, &swatch::color);

    std::vector<swatch> unique;
    for (auto const& s : swatches)
        if (!unique.empty() && unique.back().color == s.color)
            unique.back().weight += s.weight;
        else
            unique.push_back(s);

    return unique;
}

}  // namespace arcana::palette
