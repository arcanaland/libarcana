// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card.hpp>
#include <arcana/error.hpp>

#include <expected>
#include <filesystem>
#include <string_view>

namespace arcana
{

// Copy an artwork into a deck where discovery finds it for `ref`
//
// `image_root` is one root's directory name, e.g. "h1200", "ansi32" or "scalable", and
// `source`'s extension must be one that root reads. A file of the same name is replaced,
// but the same artwork in another format is left in place.
//
// Returns the path written
[[nodiscard]] std::expected<std::filesystem::path, error> write_card_image(
    std::filesystem::path const& deck_root, std::string_view image_root, card_reference const& ref,
    std::filesystem::path const& source
);

// Copy a card back design's artwork into a deck
[[nodiscard]] std::expected<std::filesystem::path, error> write_card_back_image(
    std::filesystem::path const& deck_root, std::string_view image_root,
    std::string_view design_key, std::filesystem::path const& source
);

}  // namespace arcana
