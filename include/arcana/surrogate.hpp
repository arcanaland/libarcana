// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>

#include <cstddef>
#include <cstdint>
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

// One sRGB color
struct rgb8
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    // to #rrggbb
    [[nodiscard]] std::string to_hex() const;

    // from #rrggbb
    [[nodiscard]] static std::optional<rgb8> from_hex(std::string_view text);

    friend bool operator==(rgb8 const&, rgb8 const&) = default;
};

// For surrogate_file::from_rgba
struct extract_options
{
    // In [1, 16]
    int max_colors = 5;  // NOLINT(readability-magic-numbers)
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

    // Palette from 8-bit sRGB RGBA, straight alpha, packed rows, top first.
    // Identical output on every platform.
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
