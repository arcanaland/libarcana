// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Every public header shares the include/ root, so a missing link edge does not
// stop one layer from including another's. This does.

#include "sources.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>

using arcana_test::source_line;
using arcana_test::source_lines;

namespace
{

struct layer_table
{
    // Layer to the layers it may use
    std::map<std::string, std::set<std::string>> uses;

    // "arcana/<name>.hpp" to the layers of the targets that own it
    std::map<std::string, std::set<std::string>> headers;
};

layer_table parse_layers(std::string const& text)
{
    layer_table table;
    std::istringstream in{text};

    for (std::string kind, layer, value; in >> kind >> layer >> value;)
        if (kind == "uses")
            table.uses[layer].insert(value);
        else
            table.headers[value].insert(layer);

    return table;
}

// The arcana/ header a line includes
std::optional<std::string> public_include(std::string_view line)
{
    auto const skip_blanks = [&line]
    { line.remove_prefix(std::min(line.find_first_not_of(" \t"), line.size())); };

    skip_blanks();
    if (!line.starts_with('#'))
        return std::nullopt;

    line.remove_prefix(1);
    skip_blanks();
    if (!line.starts_with("include"))
        return std::nullopt;

    line.remove_prefix(std::string_view{"include"}.size());
    skip_blanks();
    if (!line.starts_with("<arcana/") && !line.starts_with("\"arcana/"))
        return std::nullopt;

    line.remove_prefix(1);
    return std::string{line.substr(0, line.find_first_of(">\""))};
}

// The layer of a file, or nothing for one that may include anything
std::optional<std::string> layer_of(layer_table const& table, std::string_view file)
{
    if (file.starts_with("src/"))
    {
        file.remove_prefix(4);
        std::size_t const slash = file.find('/');
        if (slash == std::string_view::npos)
            return std::nullopt;

        return std::string{file.substr(0, slash)};
    }

    if (file.starts_with("include/"))
    {
        auto const owned = table.headers.find(std::string{file.substr(8)});
        if (owned != table.headers.end())
            return *owned->second.begin();
    }

    return std::nullopt;
}

bool forbidden(layer_table const& table, std::string_view file, std::string_view line)
{
    auto const header = public_include(line);
    auto const from = layer_of(table, file);
    if (!header || !from)
        return false;

    auto const uses = table.uses.find(*from);
    auto const owned = table.headers.find(*header);
    if (uses == table.uses.end() || owned == table.headers.end())
        return true;

    return !uses->second.contains(*owned->second.begin());
}

}  // namespace

TEST_CASE("the layer gate fires", "[layers]")
{
    layer_table const table = parse_layers(arcana_test::read_file(LAYERS_FILE));

    CHECK(forbidden(table, "src/esoterica/model/a.cpp", "#include <arcana/deck.hpp>"));
    CHECK(forbidden(table, "src/base/toml/a.cpp", "#  include \"arcana/card.hpp\""));
    CHECK(forbidden(table, "src/deck/model/a.cpp", "#include <arcana/validation.hpp>"));
    CHECK(forbidden(table, "include/arcana/esoterica/loader.hpp", "#include <arcana/card.hpp>"));
    CHECK(forbidden(table, "src/deck/model/a.cpp", "#include <arcana/no_such_header.hpp>"));
}

TEST_CASE("the layer gate leaves allowed includes alone", "[layers]")
{
    layer_table const table = parse_layers(arcana_test::read_file(LAYERS_FILE));

    CHECK_FALSE(forbidden(table, "src/esoterica/model/a.cpp", "#include <arcana/card_id.hpp>"));
    CHECK_FALSE(forbidden(table, "src/deck/model/a.cpp", "#include <arcana/version.hpp>"));
    CHECK_FALSE(forbidden(table, "src/validation/core/a.cpp", "#include <arcana/deck.hpp>"));
    CHECK_FALSE(forbidden(table, "src/validation.cpp", "#include <arcana/deck.hpp>"));
    CHECK_FALSE(forbidden(table, "src/base/toml/a.cpp", "// #include <arcana/deck.hpp>"));
}

TEST_CASE("every public header belongs to one layer", "[layers]")
{
    namespace fs = std::filesystem;

    layer_table const table = parse_layers(arcana_test::read_file(LAYERS_FILE));
    fs::path const root = fs::path{SOURCE_ROOT} / "include";

    std::size_t seen = 0;
    for (auto const& entry : fs::recursive_directory_iterator{root})
    {
        if (!entry.is_regular_file())
            continue;

        fs::path header = fs::relative(entry.path(), root);
        if (header.extension() == ".in")
            header.replace_extension();

        INFO(header.generic_string());
        auto const owned = table.headers.find(header.generic_string());
        CHECK((owned != table.headers.end() && owned->second.size() == 1));
        ++seen;
    }

    CHECK(seen > 0);
}

TEST_CASE("no file includes a public header its layer may not use", "[layers]")
{
    layer_table const table = parse_layers(arcana_test::read_file(LAYERS_FILE));

    for (source_line const& line : source_lines())
        if (forbidden(table, line.file, line.text))
            FAIL_CHECK(line.where() << " crosses a layer: " << line.text);
}
