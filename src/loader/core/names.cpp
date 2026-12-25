// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "names.hpp"

#include "toml_file.hpp"
#include "toml_read.hpp"

#include <utf8_path.hpp>

#include <system_error>
#include <utility>

namespace arcana::detail
{

namespace
{

namespace fs = std::filesystem;

constexpr std::string_view rank_placeholder = "{rank}";
constexpr std::string_view suit_placeholder = "{suit}";

// "pt_BR" and "pt-BR" both reduce to "pt". Empty when the tag carries no region.
std::string_view base_language(std::string_view tag)
{
    auto const separator = tag.find_first_of("_-");
    if (separator == std::string_view::npos)
        return {};

    return tag.substr(0, separator);
}

fs::path names_file_for(fs::path const& names_dir, std::string_view language)
{
    if (language.empty())
        return {};

    std::error_code ec;
    fs::path candidate = names_dir / path_from_utf8(std::string(language) + ".toml");

    if (fs::is_regular_file(candidate, ec))
        return candidate;

    return {};
}

fs::path choose_names_file(fs::path const& names_dir, std::vector<std::string> const& languages)
{
    for (auto const& language : languages)
    {
        if (auto exact = names_file_for(names_dir, language); !exact.empty())
            return exact;

        if (auto base = names_file_for(names_dir, base_language(language)); !base.empty())
            return base;
    }

    if (auto english = names_file_for(names_dir, "en"); !english.empty())
        return english;

    std::error_code ec;
    for (auto const& entry : fs::directory_iterator(names_dir, ec))
        if (entry.is_regular_file() && entry.path().extension() == ".toml")
            return entry.path();

    return {};
}

}  // namespace

name_catalog name_catalog::load(
    fs::path const& deck_root, std::vector<std::string> const& languages
)
{
    name_catalog result;

    fs::path const names_dir = deck_root / "names";
    std::error_code ec;
    if (!fs::is_directory(names_dir, ec))
        return result;

    auto const chosen = choose_names_file(names_dir, languages);
    if (chosen.empty())
        return result;

    auto parsed = parse_toml_file(chosen);
    if (!parsed)
        return result;

    result.table_ = *std::move(parsed);
    result.loaded_ = true;
    return result;
}

std::optional<std::string> name_catalog::lookup(std::span<std::string_view const> path) const
{
    if (!loaded_ || path.empty())
        return std::nullopt;

    auto node = table_[path.front()];
    for (auto const& key : path.subspan(1))
        node = node[key];

    return get_string(node);
}

std::string compose_minor_name(std::string_view name_template, minor_parts const& parts)
{
    std::string result;
    result.reserve(name_template.size());

    for (std::size_t pos = 0; pos < name_template.size();)
    {
        if (name_template.compare(pos, rank_placeholder.size(), rank_placeholder) == 0)
        {
            result += parts.rank;
            pos += rank_placeholder.size();
        }
        else if (name_template.compare(pos, suit_placeholder.size(), suit_placeholder) == 0)
        {
            result += parts.suit;
            pos += suit_placeholder.size();
        }
        else
        {
            result.push_back(name_template[pos]);
            ++pos;
        }
    }

    return result;
}

std::optional<std::string> compose_minor_name_from(
    std::string_view name_template, layer_parts const& parts
)
{
    if (!parts.rank && name_template.contains(rank_placeholder))
        return std::nullopt;

    if (!parts.suit && name_template.contains(suit_placeholder))
        return std::nullopt;

    return compose_minor_name(
        name_template, {.rank = parts.rank ? std::string_view{*parts.rank} : std::string_view{},
                        .suit = parts.suit ? std::string_view{*parts.suit} : std::string_view{}}
    );
}

}  // namespace arcana::detail
