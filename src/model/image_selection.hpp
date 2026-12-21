// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

// Picking one artwork by kind and size, for a card and a card back alike

#include <arcana/card.hpp>

#include <optional>
#include <span>

namespace arcana::detail
{

// Prefers the smallest raster at or above the target, and one of no size last
[[nodiscard]] std::optional<card_image> best_raster_for_height(
    std::span<card_image const> images, int target_height
);

// Prefers the largest ANSI image at or below the target, and one of no size last
[[nodiscard]] std::optional<card_image> best_ansi_for_lines(
    std::span<card_image const> images, int target_lines
);

[[nodiscard]] std::optional<card_image> scalable_image(std::span<card_image const> images);

}  // namespace arcana::detail
