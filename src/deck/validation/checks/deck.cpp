// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "deck.hpp"

#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>

namespace arcana::validation
{

namespace
{

void report_missing(
    check_context const& ctx, toml::table const& table, std::string const& where,
    std::span<std::string_view const> keys
)
{
    for (auto const key : keys)
        if (!table.contains(key))
            ctx.report({
                .message = std::format("{} is missing the required key '{}'", where, key),
                .key = std::format("{}.{}", where, key),
            });
}

// Each table entry of a [deck] array of tables
void report_missing_in_entries(
    check_context const& ctx, std::string_view array, std::span<std::string_view const> keys
)
{
    auto const* entries = ctx.doc["deck"][array].as_array();
    if (entries == nullptr)
        return;

    for (std::size_t index = 0; index < entries->size(); ++index)
        if (auto const* entry = entries->get(index)->as_table())
            report_missing(ctx, *entry, std::format("deck.{}[{}]", array, index), keys);
}

}  // namespace

void check_missing_required_field(check_context const& ctx)
{
    // schema_version is here for completeness: a deck without it does not load
    constexpr std::array<std::string_view, 3> deck_keys{"schema_version", "name", "version"};
    constexpr std::array<std::string_view, 2> link_keys{"rel", "url"};
    constexpr std::array<std::string_view, 2> relation_keys{"rel", "target"};

    if (auto const* deck = ctx.doc["deck"].as_table())
        report_missing(ctx, *deck, "deck", deck_keys);

    report_missing_in_entries(ctx, "links", link_keys);
    report_missing_in_entries(ctx, "related", relation_keys);
}

}  // namespace arcana::validation
