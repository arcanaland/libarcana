// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>

#include <toml++/toml.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <string_view>

namespace arcana::detail
{

struct schema_version
{
    std::uint32_t major;
    std::uint32_t minor;
};

// Two decimal integers separated by a dot, or nullopt
[[nodiscard]] std::optional<schema_version> parse_schema_version(std::string_view text);

[[nodiscard]] std::expected<schema_version, error> read_schema_version(
    toml::table const& document, std::filesystem::path const& deck_directory
);

}  // namespace arcana::detail
