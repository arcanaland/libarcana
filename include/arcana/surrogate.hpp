// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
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

    // `#rrggbb`, lower case, as a surrogate file writes it
    [[nodiscard]] std::string to_hex() const;

    // The inverse of to_hex(): `#` and six lower-case hex digits, nothing else
    [[nodiscard]] static std::optional<rgb8> from_hex(std::string_view text);

    friend bool operator==(rgb8 const&, rgb8 const&) = default;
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

    friend bool operator==(surrogate_file const&, surrogate_file const&) = default;
};

// Reads one surrogate file.
[[nodiscard]] std::expected<surrogate_file, error> read_surrogate_file(
    std::filesystem::path const& path
);

// The text of a surrogate file: a generator header, then each non-empty key.
//
// Returns invalid_argument for anything the file could not carry: a weight
// outside (0, 1] or that rounds to 0.000, weights that differ in length from
// the palette or sum past 1.01, or a thumbhash that is empty or not Base64.
[[nodiscard]] std::expected<std::string, error> format_surrogate_file(
    surrogate_file const& surrogate
);

// Formats, then replaces the file at path atomically, creating its parents.
[[nodiscard]] std::expected<void, error> write_surrogate_file(
    std::filesystem::path const& path, surrogate_file const& surrogate
);

// Where a card's surrogate goes, relative to the deck root,
// e.g. "surrogate/major_arcana/06.two_women.toml".
[[nodiscard]] std::expected<std::filesystem::path, error> surrogate_path(
    card_id const& id, std::optional<std::string_view> variant_key = std::nullopt
);

// Where a card back design's surrogate goes, relative to the deck root.
[[nodiscard]] std::expected<std::filesystem::path, error> surrogate_back_path(
    std::string_view design_key
);

}  // namespace arcana
