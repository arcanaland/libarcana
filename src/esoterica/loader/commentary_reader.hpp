// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/error.hpp>
#include <arcana/esoterica/commentary.hpp>

#include <toml++/toml.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>

namespace arcana::esoterica::detail
{

// The parsed file
struct commentary_document
{
    toml::table table;
};

enum class read_failure : std::uint8_t
{
    unreadable,
    not_toml,

    // it's TOML but doesn't have a schema_version
    not_a_commentary,

    malformed_version,
    unsupported_major,
};

struct read_problem
{
    read_failure reason;
    error problem;
};

[[nodiscard]] std::expected<commentary, read_problem> read_commentary(
    std::filesystem::path const& file
);

}  // namespace arcana::esoterica::detail
