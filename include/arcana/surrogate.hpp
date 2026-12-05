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

// One sRGB color
struct rgb8
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    // `#rrggbb`, lower case, as a surrogate file writes it
    [[nodiscard]] std::string to_hex() const;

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

}  // namespace arcana
