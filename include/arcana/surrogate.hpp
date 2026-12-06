// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/color.hpp>
#include <arcana/error.hpp>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace arcana
{

struct card_id;

// Bounds for extract_options::max_colors
inline constexpr int default_max_colors = 5;
inline constexpr int max_num_colors = 16;

// For surrogate_file::from_rgba
struct extract_options
{
    // In [1, max_num_colors]
    int max_colors = default_max_colors;
};

// The surrogate TOML file
struct surrogate_file
{
    // Dominant colors
    std::vector<rgb8> palette;

    // The share of the artwork for the colors
    std::vector<double> palette_weights;

    // base64
    std::optional<std::string> thumbhash;

    // The file's text with header
    [[nodiscard]] std::expected<std::string, error> to_toml() const;

    // Palette from pixel data. Bytes are:
    // - 8-bit sRGB RGBA (straight alpha)
    // - Dense row-major
    [[nodiscard]] static std::expected<surrogate_file, error> from_rgba(
        std::span<std::byte const> rgba, int width, int height, extract_options options = {}
    );

    friend bool operator==(surrogate_file const&, surrogate_file const&) = default;
};

// Reads one surrogate file.
[[nodiscard]] std::expected<surrogate_file, error> read_surrogate_file(
    std::filesystem::path const& path
);

// Write a card's surrogate file
//
// Returns the path written
[[nodiscard]] std::expected<std::filesystem::path, error> write_card_surrogate(
    std::filesystem::path const& deck_root, card_id const& id, surrogate_file const& surrogate,
    std::optional<std::string_view> variant_key = std::nullopt
);

// Write a card back design's surrogate
[[nodiscard]] std::expected<std::filesystem::path, error> write_card_back_surrogate(
    std::filesystem::path const& deck_root, std::string_view design_key,
    surrogate_file const& surrogate
);

}  // namespace arcana
