// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "document.hpp"

#include "manifest.hpp"

#include <deck_state.hpp>
#include <toml_file.hpp>
#include <utf8_path.hpp>

#include <arcana/deck.hpp>

#include <format>
#include <sstream>
#include <string>
#include <utility>

namespace arcana::detail
{

std::expected<std::shared_ptr<deck_document const>, error> load_deck_document(
    std::filesystem::path const& deck_directory
)
{
    std::filesystem::path const toml_path = deck_directory / deck_manifest_filename;

    auto parsed = parse_toml_file(toml_path);
    if (!parsed)
    {
        return std::unexpected(
            error{
                .code = error_code::parse_error,
                .message = std::format(
                    "failed to parse {}: {}", utf8_of(toml_path), parsed.error().description
                )
            }
        );
    }

    auto document = std::make_shared<deck_document>(*std::move(parsed));
    if (document->table["deck"].as_table() == nullptr)
    {
        return std::unexpected(
            error{
                .code = error_code::parse_error,
                .message = std::format("{} has no [deck] table", utf8_of(toml_path))
            }
        );
    }

    return document;
}

std::string deck_state::source_toml() const
{
    if (!document)
        return {};

    std::ostringstream out;
    out << document->table;
    return std::move(out).str();
}

}  // namespace arcana::detail
