// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace arcana
{

// One sRGB colour
struct rgb8
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    friend bool operator==(rgb8 const&, rgb8 const&) = default;
};

// A surrogate file: what stands in for a card's or back's artwork
struct surrogate_file
{
    // Dominant colours, most prominent first
    std::vector<rgb8> palette;

    // The share of the artwork each palette entry represents, by position
    std::vector<double> palette_weights;

    // Base64, as written
    std::optional<std::string> thumbhash;

    friend bool operator==(surrogate_file const&, surrogate_file const&) = default;
};

// Reads one surrogate file.
//
// Returns parse_error for bad TOML, an unknown key, a value of the wrong type, a
// palette entry other than lower-case `#rrggbb`, or a weight outside (0, 1].
// Does not check that the palette and its weights agree.
[[nodiscard]] std::expected<surrogate_file, error> read_surrogate_file(
    std::filesystem::path const& path
);

}  // namespace arcana
