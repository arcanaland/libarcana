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

// Copy an image into a deck for a specific card reference
//
// Returns the path written
[[nodiscard]] std::expected<std::filesystem::path, error> write_card_image(
    std::filesystem::path const& deck_root, std::string_view image_root, card_reference const& ref,
    std::filesystem::path const& source
);

// Copy an image for a card back for a specifc design key
//
// Returns the path written
[[nodiscard]] std::expected<std::filesystem::path, error> write_card_back_image(
    std::filesystem::path const& deck_root, std::string_view image_root,
    std::string_view design_key, std::filesystem::path const& source
);

}  // namespace arcana
