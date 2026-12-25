// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "markdown.hpp"
#include "sources.hpp"

#include <key_registry.hpp>

#include <arcana/esoterica/registry.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using arcana::esoterica::is_registered_correspondence;
using arcana::esoterica::is_registered_passage;
using arcana::esoterica::detail::correspondence_registry;
using arcana::esoterica::detail::passage_registry;

namespace
{

// The first cell of every table row under one heading of the pinned text
std::vector<std::string> keys_under(std::string_view slug)
{
    if (std::string_view{SPECIFICATION_ESOTERICA_FILE}.empty())
        SKIP("configured with ARCANA_FETCH_SPECIFICATION=OFF");

    std::vector<std::string> keys;
    bool inside = false;

    std::istringstream lines{arcana_test::read_file(SPECIFICATION_ESOTERICA_FILE)};
    for (std::string line; std::getline(lines, line);)
    {
        if (line.starts_with('#'))
        {
            auto const headings = arcana_test::headings_of(line);
            inside = !headings.empty() && headings.front().slug == slug;
        }
        else if (inside && line.starts_with("| `"))
        {
            keys.push_back(line.substr(3, line.find('`', 3) - 3));
        }
    }

    return keys;
}

template <typename Registry>
std::vector<std::string> strings(Registry const& registry)
{
    return {registry.begin(), registry.end()};
}

}  // namespace

TEST_CASE("the passage registry is the pinned specification's", "[esoterica]")
{
    CHECK(keys_under("52-the-passage-registry") == strings(passage_registry));
}

TEST_CASE("the correspondence registry is the pinned specification's", "[esoterica]")
{
    CHECK(keys_under("62-the-correspondence-registry") == strings(correspondence_registry));
}

TEST_CASE("is_registered_passage", "[esoterica]")
{
    CHECK(is_registered_passage("text"));
    CHECK(is_registered_passage("advice.work"));
    CHECK(is_registered_passage("reversed.text"));
    CHECK(is_registered_passage("reversed.advice.timing"));

    CHECK_FALSE(is_registered_passage(""));
    CHECK_FALSE(is_registered_passage("advice"));
    CHECK_FALSE(is_registered_passage("x_note"));
    CHECK_FALSE(is_registered_passage("reversed"));
    CHECK_FALSE(is_registered_passage("reversed."));
    CHECK_FALSE(is_registered_passage("reversed.x_note"));
    CHECK_FALSE(is_registered_passage("reversed.reversed.text"));
    CHECK_FALSE(is_registered_passage("element"));
}

TEST_CASE("is_registered_correspondence", "[esoterica]")
{
    CHECK(is_registered_correspondence("element"));
    CHECK(is_registered_correspondence("hebrew_letter_value"));

    CHECK_FALSE(is_registered_correspondence(""));
    CHECK_FALSE(is_registered_correspondence("x_numerology"));
    CHECK_FALSE(is_registered_correspondence("reversed.element"));
    CHECK_FALSE(is_registered_correspondence("text"));
}
