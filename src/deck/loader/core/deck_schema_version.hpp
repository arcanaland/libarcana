// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <schema_version.hpp>

#include <arcana/error.hpp>

#include <toml++/toml.hpp>

#include <expected>
#include <filesystem>

namespace arcana::detail
{

[[nodiscard]] std::expected<schema_version, error> read_schema_version(
    toml::table const& document, std::filesystem::path const& deck_directory
);

}  // namespace arcana::detail
