// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "commentary_reader.hpp"

#include <card_groups.hpp>
#include <commentary_impl.hpp>
#include <identifiers.hpp>
#include <schema_version.hpp>
#include <toml_file.hpp>
#include <toml_read.hpp>
#include <utf8_path.hpp>

#include <arcana/esoterica/loader.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace arcana::esoterica
{

namespace detail
{

namespace
{

using arcana::detail::get_string;
using arcana::detail::get_string_array;
using arcana::detail::get_string_or;

// ----- Document order -------------

// toml++ iterates a table in sorted key order, so order is recovered from where
// each key was written.
struct item
{
    toml::source_position at;
    std::string key;
    toml::node const* value;
};

void sort_by_position(std::vector<item>& items)
{
    std::ranges::stable_sort(
        items, [](item const& left, item const& right) { return left.at < right.at; }
    );
}

std::vector<item> items_of(toml::table const& table)
{
    std::vector<item> items;
    items.reserve(table.size());

    for (auto const& [key, value] : table)
        items.push_back({.at = key.source().begin, .key = std::string{key.str()}, .value = &value});

    sort_by_position(items);
    return items;
}

// Every non-table beneath `table`. `path` is the dotted key so far, and is
// restored on return.
void collect_leaves(toml::table const& table, std::string& path, std::vector<item>& leaves)
{
    auto const parent_size = path.size();

    for (auto const& [key, value] : table)
    {
        if (!data::is_custom_name(key.str()))
            continue;

        if (parent_size != 0)
            path += '.';
        path += key.str();

        if (auto const* nested = value.as_table())
            collect_leaves(*nested, path, leaves);
        else
            leaves.push_back({.at = key.source().begin, .key = path, .value = &value});

        path.resize(parent_size);
    }
}

std::vector<item> leaves_of(toml::table const& table)
{
    std::vector<item> leaves;
    std::string path;
    collect_leaves(table, path, leaves);
    sort_by_position(leaves);
    return leaves;
}

// ----- Values -------------

std::optional<std::string> non_empty_string(toml::node const* node)
{
    auto const* text = node != nullptr ? node->as_string() : nullptr;
    if (text == nullptr || text->get().empty())
        return std::nullopt;

    return text->get();
}

// Converts every element of an array, or none of it
template <typename T, typename Convert>
std::optional<std::vector<T>> whole_array(toml::node const& node, Convert convert)
{
    auto const* array = node.as_array();
    if (array == nullptr || array->empty())
        return std::nullopt;

    std::vector<T> converted;
    converted.reserve(array->size());

    for (auto const& element : *array)
    {
        std::optional<T> one = convert(&element);
        if (!one)
            return std::nullopt;

        converted.push_back(*std::move(one));
    }

    return converted;
}

std::optional<text_value> text_from(toml::node const* node)
{
    if (node == nullptr)
        return std::nullopt;

    if (auto text = non_empty_string(node))
        return text_value{*std::move(text)};

    if (auto list = whole_array<std::string>(*node, non_empty_string))
        return text_value{*std::move(list)};

    return std::nullopt;
}

std::optional<scalar> scalar_from(toml::node const* node)
{
    if (auto const* boolean = node->as_boolean())
        return scalar{boolean->get()};
    if (auto const* integer = node->as_integer())
        return scalar{integer->get()};
    if (auto const* number = node->as_floating_point())
        return scalar{number->get()};
    if (auto const* text = node->as_string())
        return scalar{text->get()};

    return std::nullopt;
}

std::optional<correspondence_value> correspondence_from(toml::node const& node)
{
    if (auto one = scalar_from(&node))
        return correspondence_value{*std::move(one)};

    if (auto list = whole_array<scalar>(node, scalar_from))
        return correspondence_value{*std::move(list)};

    return std::nullopt;
}

// ----- [meta] -------------

template <typename Enum>
struct token
{
    std::string_view name;
    Enum value;
};

constexpr auto commentary_types = std::to_array<token<commentary_type>>({
    {.name = "book", .value = commentary_type::book},
    {.name = "chapter", .value = commentary_type::chapter},
    {.name = "article", .value = commentary_type::article},
    {.name = "webpage", .value = commentary_type::webpage},
    {.name = "manuscript", .value = commentary_type::manuscript},
    {.name = "document", .value = commentary_type::document},
    {.name = "tradition", .value = commentary_type::tradition},
});

constexpr auto work_relations = std::to_array<token<work_relation>>({
    {.name = "transcribes", .value = work_relation::transcribes},
    {.name = "abridges", .value = work_relation::abridges},
    {.name = "annotates", .value = work_relation::annotates},
});

constexpr auto commentary_rels = std::to_array<token<commentary_rel>>({
    {.name = "pattern", .value = commentary_rel::pattern},
    {.name = "about", .value = commentary_rel::about},
});

constexpr auto sharing_vocabulary = std::to_array<token<sharing_terms>>({
    {.name = "full", .value = sharing_terms::full},
    {.name = "none", .value = sharing_terms::none},
});

template <typename Enum, std::size_t N>
Enum value_of(std::array<token<Enum>, N> const& tokens, std::string_view name, Enum fallback)
{
    auto const found = std::ranges::find(tokens, name, &token<Enum>::name);
    return found != tokens.end() ? found->value : fallback;
}

commentary_type type_from(std::optional<std::string> const& name)
{
    return name ? value_of(commentary_types, *name, commentary_type::other)
                : commentary_type::unstated;
}

std::vector<commentary_relation> read_related(toml::array const* rows)
{
    std::vector<commentary_relation> related;
    if (rows == nullptr)
        return related;

    for (auto const& row : *rows)
    {
        auto const* table = row.as_table();
        if (table == nullptr)
            continue;

        auto rel = get_string((*table)["rel"]);
        auto target = get_string((*table)["target"]);
        if (!rel || !target)
            continue;

        related.push_back({
            .rel = value_of(commentary_rels, *rel, commentary_rel::other),
            .rel_name = *rel,
            .target = *std::move(target),
            .title = get_string((*table)["title"]),
            .key = get_string((*table)["key"]),
        });
    }

    return related;
}

std::optional<commentary_work> read_work(toml::table const* table)
{
    if (table == nullptr)
        return std::nullopt;

    auto const& work = *table;
    auto const type_name = get_string(work["type"]);

    return commentary_work{
        .name = get_string(work["name"]),
        .author = get_string(work["author"]),
        .type = type_from(type_name),
        .type_name = type_name,
        .publisher = get_string(work["publisher"]),
        .published_date = get_string(work["published_date"]),
        .isbn = get_string(work["isbn"]),
        .url = get_string(work["url"]),
        .rights_status = get_string(work["rights_status"]),
    };
}

commentary_metadata read_metadata(toml::table const& meta)
{
    auto const type_name = get_string(meta["type"]);
    auto const relation_name = get_string(meta["relation"]);

    auto const sharing = [&meta](std::string_view key)
    { return value_of(sharing_vocabulary, get_string_or(meta[key]), sharing_terms::unstated); };

    return {
        .schema_version = get_string_or(meta["schema_version"]),
        .identifier = get_string(meta["identifier"]),
        .name = get_string_or(meta["name"]),
        .license = get_string(meta["license"]),
        .type = type_from(type_name),
        .type_name = type_name,
        .version = get_string(meta["version"]),
        .author = get_string(meta["author"]),
        .relation = relation_name ? value_of(work_relations, *relation_name, work_relation::other)
                                  : work_relation::unstated,
        .relation_name = relation_name,
        .related = read_related(meta["related"].as_array()),
        .citation = get_string(meta["citation"]),
        .description = get_string(meta["description"]),
        .default_language = get_string(meta["default_language"]),
        .translates = get_string(meta["translates"]),
        .copyright = get_string(meta["copyright"]),
        .attribution = get_string(meta["attribution"]),
        .redistribution = sharing("redistribution"),
        .derivation = sharing("derivation"),
        .tags = get_string_array(meta["tags"]),
        .work = read_work(meta["work"].as_table()),
    };
}

// ----- Slots -------------

// ESOTERICA.md#appendix-b-reserved-and-deprecated-names
bool is_reserved_passage(std::string_view key)
{
    return key == "reversed" || key == "upright" || key.starts_with("symbols.") ||
           key.starts_with("reversed.reversed.");
}

std::vector<passage> read_passages(toml::table const& slot)
{
    std::vector<passage> passages;

    for (item& leaf : leaves_of(slot))
    {
        if (is_reserved_passage(leaf.key))
            continue;

        if (auto value = text_from(leaf.value))
            passages.push_back({.key = std::move(leaf.key), .value = *std::move(value)});
    }

    return passages;
}

std::vector<correspondence> read_correspondences(toml::table const& slot)
{
    std::vector<correspondence> correspondences;

    for (item& leaf : leaves_of(slot))
        if (auto value = correspondence_from(*leaf.value))
            correspondences.push_back({.key = std::move(leaf.key), .value = *std::move(value)});

    return correspondences;
}

// The tables of a slot keyed by one custom name, with the text each must have
template <typename Visit>
void for_each_note(toml::table const& slot, Visit visit)
{
    for (item& one : items_of(slot))
    {
        auto const* fields = one.value->as_table();
        if (fields == nullptr || !data::is_custom_name(one.key))
            continue;

        if (auto text = text_from(fields->get("text")))
            visit(std::move(one.key), *std::move(text), *fields);
    }
}

std::vector<symbol> read_symbols(toml::table const& slot)
{
    std::vector<symbol> symbols;

    for_each_note(
        slot,
        [&symbols](std::string key, text_value text, toml::table const& fields)
        {
            symbols.push_back({
                .key = std::move(key),
                .text = std::move(text),
                .label = non_empty_string(fields.get("label")),
                .artwork = non_empty_string(fields.get("artwork")),
            });
        }
    );

    return symbols;
}

std::vector<artwork_note> read_artwork(toml::table const& slot)
{
    std::vector<artwork_note> notes;

    for_each_note(
        slot,
        [&notes](std::string key, text_value text, toml::table const& fields)
        {
            notes.push_back({
                .key = std::move(key),
                .text = std::move(text),
                .label = non_empty_string(fields.get("label")),
            });
        }
    );

    return notes;
}

entry_content read_content(toml::table const& target)
{
    constexpr auto defined_slots = std::to_array<std::string_view>(
        {"passages", "symbols", "artwork", "correspondences", "cards"}
    );

    entry_content content;

    if (auto const* slot = target["passages"].as_table())
        content.passages = read_passages(*slot);
    if (auto const* slot = target["symbols"].as_table())
        content.symbols = read_symbols(*slot);
    if (auto const* slot = target["artwork"].as_table())
        content.artwork = read_artwork(*slot);
    if (auto const* slot = target["correspondences"].as_table())
        content.correspondences = read_correspondences(*slot);

    for (item& slot : items_of(target))
        if (std::ranges::find(defined_slots, slot.key) == defined_slots.end() &&
            data::is_custom_name(slot.key))
            content.undefined_slots.push_back(std::move(slot.key));

    return content;
}

// ----- Targets -------------

std::vector<card_entry> read_cards(toml::table const* cards)
{
    std::vector<card_entry> entries;
    if (cards == nullptr)
        return entries;

    for (item const& one : items_of(*cards))
    {
        auto const* target = one.value->as_table();
        auto id = card_id::parse(one.key);
        if (target == nullptr || !id)
            continue;

        entries.push_back({.id = *std::move(id), .content = read_content(*target)});
    }

    return entries;
}

group_family family_of(data::builtin_family family)
{
    switch (family)
    {
        case data::builtin_family::all:
            return group_family::all;
        case data::builtin_family::arcana:
            return group_family::arcana;
        case data::builtin_family::classes:
            return group_family::classes;
        case data::builtin_family::suits:
            return group_family::suits;
        case data::builtin_family::ranks:
            return group_family::ranks;
    }

    std::unreachable();
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): the order a group key writes them
std::optional<group_id> member_group_from(std::string_view family, std::string_view member)
{
    if (family == "custom")
    {
        if (!data::is_custom_name(member))
            return std::nullopt;

        return group_id{.family = group_family::custom, .member = std::string{member}};
    }

    auto group = data::builtin_group_from(family, member);
    if (!group)
        return std::nullopt;

    return group_id{.family = family_of(group->family), .member = std::move(group->member)};
}

std::vector<card_id> read_members(toml::table const& target)
{
    std::vector<card_id> members;

    for (std::string const& text : get_string_array(target["cards"]))
        if (auto id = card_id::parse(text))
            members.push_back(*std::move(id));

    return members;
}

struct placed_group
{
    toml::source_position at;
    group_entry entry;
};

void add_group(std::vector<placed_group>& found, item const& one, std::optional<group_id> id)
{
    auto const* target = one.value->as_table();
    if (target == nullptr || !id)
        return;

    bool const custom = id->family == group_family::custom;
    found.push_back(
        {.at = one.at,
         .entry = {
             .id = *std::move(id),
             .cards = custom ? read_members(*target) : std::vector<card_id>{},
             .content = read_content(*target),
         }}
    );
}

// The group a key directly under [group] names on its own, if it is not a family
std::optional<group_id> whole_group_from(std::string_view key)
{
    if (key == "all")
        return group_id{.family = group_family::all, .member = {}};

    if (data::is_qualified_identifier(key))
        return group_id{.family = group_family::identified, .member = std::string{key}};

    return std::nullopt;
}

std::vector<group_entry> read_groups(toml::table const* groups)
{
    if (groups == nullptr)
        return {};

    std::vector<placed_group> found;

    for (item const& one : items_of(*groups))
    {
        // ESOTERICA.md#33-group-identifiers: the slash tells the two apart
        if (one.key == "all" || one.key.contains('/'))
            add_group(found, one, whole_group_from(one.key));
        else if (auto const* family = one.value->as_table())
            for (item const& member : items_of(*family))
                add_group(found, member, member_group_from(one.key, member.key));
    }

    // Families interleave
    std::ranges::stable_sort(
        found,
        [](placed_group const& left, placed_group const& right) { return left.at < right.at; }
    );

    std::vector<group_entry> entries;
    entries.reserve(found.size());
    for (placed_group& one : found)
        entries.push_back(std::move(one.entry));

    return entries;
}

// ----- The file -------------

std::unexpected<read_problem> failure(
    read_failure reason, error_code code, std::filesystem::path const& file, std::string_view detail
)
{
    return std::unexpected(
        read_problem{
            .reason = reason,
            .problem = {.code = code, .message = std::format("{}: {}", utf8_of(file), detail)}
        }
    );
}

}  // namespace

std::expected<commentary, read_problem> read_commentary(std::filesystem::path const& file)
{
    std::error_code ec;
    auto const status = std::filesystem::status(file, ec);

    if (status.type() == std::filesystem::file_type::not_found)
        return failure(read_failure::unreadable, error_code::not_found, file, "no such file");

    // Opening a directory succeeds on Linux, and reads as an empty file
    if (std::filesystem::is_directory(status))
        return failure(
            read_failure::unreadable, error_code::parse_error, file, "is a directory, not a file"
        );

    auto parsed = arcana::detail::parse_toml_file(file);
    if (!parsed)
    {
        bool const unreadable = parsed.error().reason == arcana::detail::toml_failure::unreadable;
        return failure(
            unreadable ? read_failure::unreadable : read_failure::not_toml, error_code::parse_error,
            file, parsed.error().description
        );
    }

    auto document = std::make_shared<commentary_document const>(*std::move(parsed));
    auto const& table = document->table;

    auto const* meta = table["meta"].as_table();
    if (meta == nullptr || !meta->contains("schema_version"))
    {
        return failure(
            read_failure::not_a_commentary, error_code::parse_error, file,
            "[meta].schema_version is required"
        );
    }

    auto metadata = read_metadata(*meta);

    auto const version = arcana::detail::parse_schema_version(metadata.schema_version);
    if (!version)
    {
        return failure(
            read_failure::malformed_version, error_code::parse_error, file,
            R"([meta].schema_version must be a string of two decimal integers, e.g. "1.0")"
        );
    }

    if (version->major != 1)
    {
        return failure(
            read_failure::unsupported_major, error_code::unsupported_version, file,
            std::format("[meta].schema_version {} is not supported", metadata.schema_version)
        );
    }

    return commentary_builder::make({
        .path = file,
        .metadata = std::move(metadata),
        .cards = read_cards(table["card"].as_table()),
        .groups = read_groups(table["group"].as_table()),
        .document = document,
    });
}

}  // namespace detail

std::expected<commentary, error> load_commentary(std::filesystem::path const& file)
{
    return detail::read_commentary(file).transform_error([](detail::read_problem&& failed)
                                                         { return std::move(failed.problem); });
}

}  // namespace arcana::esoterica
