// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>
#include <arcana/esoterica/commentary.hpp>

#include <expected>
#include <filesystem>

namespace arcana::esoterica
{

// Load one commentary file.
//
// Returns
//   not_found - missing file
//   unsupported_version - can't read this one
//   parse_error - shit's busted
std::expected<commentary, error> load_commentary(std::filesystem::path const& file);

}  // namespace arcana::esoterica
