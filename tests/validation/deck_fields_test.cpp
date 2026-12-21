// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "fixture.hpp"
#include "temp_dir.hpp"

#include <arcana/loader.hpp>
#include <arcana/validation.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

using arcana::diagnostic;
using arcana::severity;
using arcana_test::codes_of;
using arcana_test::validate_fixture;

namespace
{

constexpr std::string_view missing_required = "missing-required-field";

std::vector<std::string> keys_of(std::vector<diagnostic> const& found)
{
    std::vector<std::string> keys;
    keys.reserve(found.size());
    for (auto const& one : found)
        keys.push_back(one.key.value_or("<none>"));

    return keys;
}

std::vector<diagnostic> missing_in(std::string_view fixture)
{
    auto found = validate_fixture(fixture);
    std::erase_if(found, [](diagnostic const& one) { return one.code != missing_required; });

    for (auto const& one : found)
    {
        CHECK(one.level == severity::error);
        CHECK_FALSE(one.path.has_value());
        CHECK_FALSE(one.card.has_value());
    }

    return found;
}

bool fires_missing_required(std::vector<diagnostic> const& found)
{
    auto const codes = codes_of(found);
    return std::ranges::find(codes, missing_required) != codes.end();
}

}  // namespace

TEST_CASE("a deck without name and version is reported once per key", "[validation][deck]")
{
    auto const found = missing_in("validation/deck/missing-name-version-error");

    REQUIRE(keys_of(found) == std::vector<std::string>{"deck.name", "deck.version"});
    CHECK(found[0].message.contains("'name'"));
    CHECK(found[1].message.contains("'version'"));
}

TEST_CASE("a links entry without url is reported by its index", "[validation][deck]")
{
    auto const found = missing_in("validation/deck/link-without-url-error");

    REQUIRE(keys_of(found) == std::vector<std::string>{"deck.links[1].url"});
    CHECK(found[0].message.contains("deck.links[1]"));
}

TEST_CASE("a related entry without target is reported by its index", "[validation][deck]")
{
    auto const found = missing_in("validation/deck/relation-without-target-error");

    REQUIRE(keys_of(found) == std::vector<std::string>{"deck.related[0].target"});
}

TEST_CASE("a deck without schema_version does not reach validation", "[validation][deck]")
{
    arcana_test::temp_dir const deck;
    deck.write("deck.toml", "[deck]\nname = \"Invalid Tarot\"\nversion = \"1.0\"\n");

    // The loader refuses it, so there is no deck to report missing-required-field on
    auto const loaded = arcana::load_deck(deck.path());
    REQUIRE_FALSE(loaded.has_value());
    CHECK(loaded.error().code == arcana::error_code::parse_error);
    CHECK(loaded.error().message.contains("schema_version"));
}

TEST_CASE("no existing deck is missing a required key", "[validation][deck]")
{
    for (auto const fixture : arcana_test::validation_fixtures)
    {
        if (fixture.starts_with("validation/deck/"))
            continue;

        INFO(fixture);
        CHECK_FALSE(fires_missing_required(validate_fixture(fixture)));
    }

    for (auto const fixture :
         {"loader/back-sizes-deck", "loader/courts-and-cups", "loader/surrogate-deck",
          "loader/surrogate-mixed-deck"})
    {
        INFO(fixture);
        CHECK_FALSE(fires_missing_required(validate_fixture(fixture)));
    }

    std::string const corpus = REFERENCE_DECKS_DIR;
    if (corpus.empty())
        return;

    for (auto const deck : {"aquatic-tarot", "ascii-tarot", "marseille", "rider-waite-smith"})
    {
        INFO(deck);
        auto const loaded = arcana::load_deck(std::filesystem::path{corpus} / deck);
        REQUIRE(loaded.has_value());
        CHECK_FALSE(fires_missing_required(arcana::validate(*loaded)));
    }
}
