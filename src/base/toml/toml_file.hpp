// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <toml++/toml.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>

namespace arcana::detail
{

enum class toml_failure : std::uint8_t
{
    unreadable,
    malformed,
};

struct toml_file_error
{
    toml_failure reason;
    std::string description;
};

// Reads and parses a TOML file.
[[nodiscard]] std::expected<toml::table, toml_file_error> parse_toml_file(
    std::filesystem::path const& path
);

}  // namespace arcana::detail
