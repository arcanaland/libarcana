// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "image_selection.hpp"

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <ranges>
#include <span>
#include <tuple>

namespace arcana::detail
{

namespace
{

std::optional<card_image> best_of_kind(
    std::span<card_image const> images, image_kind kind, int target
)
{
    auto const size_field = (kind == image_kind::ansi) ? &card_image::lines : &card_image::height;

    // Raster prefers the smallest at or above the target
    // ANSI prefers the largest at or below the target
    bool const prefer_at_least = (kind != image_kind::ansi);

    auto candidates =
        images | std::views::filter([kind](card_image const& image) { return image.kind == kind; });

    auto const rank_of = [target, size_field, prefer_at_least](card_image const& image)
    {
        auto const& size = image.*size_field;
        if (!size)
            return std::tuple{true, false, 0, 0};

        // break ties toward the preferred side
        bool const wrong_side = prefer_at_least ? (*size < target) : (*size > target);
        return std::tuple{
            false, wrong_side, std::abs(*size - target), prefer_at_least ? *size : -*size
        };
    };

    // A sized image first, then the right side of the target, then closest.
    auto const best = std::ranges::min_element(candidates, {}, rank_of);

    if (best == std::ranges::end(candidates))
        return std::nullopt;

    return *best;
}

}  // namespace

std::optional<card_image> best_raster_for_height(
    std::span<card_image const> images, int target_height
)
{
    return best_of_kind(images, image_kind::raster, target_height);
}

std::optional<card_image> best_ansi_for_lines(std::span<card_image const> images, int target_lines)
{
    return best_of_kind(images, image_kind::ansi, target_lines);
}

std::optional<card_image> scalable_image(std::span<card_image const> images)
{
    auto const found = std::ranges::find(images, image_kind::scalable, &card_image::kind);

    if (found == images.end())
        return std::nullopt;

    return *found;
}

}  // namespace arcana::detail
