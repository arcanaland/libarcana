// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <toml++/toml.hpp>

#include <expected>
#include <filesystem>
#include <string>

namespace arcana::detail
{

// Reads and parses a TOML file. toml::parse_file takes a narrow path, which
// Windows reads in the ANSI code page.
//
// @returns the table, or a description of why it could not be read or parsed
[[nodiscard]] std::expected<toml::table, std::string> parse_toml_file(
    std::filesystem::path const& path
);

}  // namespace arcana::detail
