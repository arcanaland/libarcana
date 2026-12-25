// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "deck_schema_version.hpp"

#include "manifest.hpp"

#include <utf8_path.hpp>

#include <format>
#include <string>
#include <utility>

namespace arcana::detail
{

namespace
{

error malformed(std::filesystem::path const& deck_directory, std::string detail)
{
    return error{
        .code = error_code::parse_error,
        .message = std::format(
            "{}: {}", utf8_of(deck_directory / deck_manifest_filename), std::move(detail)
        )
    };
}

}  // namespace

std::expected<schema_version, error> read_schema_version(
    toml::table const& document, std::filesystem::path const& deck_directory
)
{
    auto const node = document["deck"]["schema_version"];
    if (!node)
        return std::unexpected(malformed(deck_directory, "[deck].schema_version is required"));

    auto const text = node.value<std::string>();
    if (!text)
    {
        return std::unexpected(
            malformed(deck_directory, R"([deck].schema_version must be a string, e.g. "2.0")")
        );
    }

    auto const version = parse_schema_version(*text);
    if (!version)
    {
        return std::unexpected(malformed(
            deck_directory,
            std::format(
                R"([deck].schema_version "{}" is not two decimal integers separated by a dot)",
                *text
            )
        ));
    }

    return *version;
}

}  // namespace arcana::detail
