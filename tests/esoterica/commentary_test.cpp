// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/card.hpp>
#include <arcana/esoterica/commentary.hpp>
#include <arcana/esoterica/loader.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

using namespace arcana::esoterica;

using arcana::card_id;
using arcana::rank;
using arcana::sharing_terms;
using arcana::suit;

namespace
{

using strings = std::vector<std::string>;

commentary load_fixture(std::string_view name)
{
    auto loaded = load_commentary(std::filesystem::path{FIXTURES_DIR} / "esoterica" / name);
    if (!loaded)
        FAIL(loaded.error().message);

    return *loaded;
}

group_entry group_of(commentary const& book, group_family family, std::string member = {})
{
    auto found = book.find_group({.family = family, .member = std::move(member)});
    REQUIRE(found);
    return *found;
}

}  // namespace

TEST_CASE("every [meta] key is read as written", "[esoterica]")
{
    auto const book = load_fixture("full.toml");

    commentary_metadata const expected{
        .schema_version = "1.0",
        .identifier = "org.example/esoterica/standard-tarot-notes",
        .name = "Notes on Standard Tarot Meanings",
        .license = "CC0-1.0",
        .type = commentary_type::manuscript,
        .type_name = "manuscript",
        .version = "3",
        .author = "Pixie Harris",
        .relation = work_relation::annotates,
        .relation_name = "annotates",
        .related =
            {{.rel = commentary_rel::pattern,
              .rel_name = "pattern",
              .target = "land.arcana/pattern/rider-waite-smith",
              .title = {},
              .key = {}},
             {.rel = commentary_rel::about,
              .rel_name = "about",
              .target = "org.example/deck/example-tarot",
              .title = "Example Tarot",
              .key = "example"},
             {.rel = commentary_rel::other,
              .rel_name = "x_responds_to",
              .target = "example.standard/esoterica/standard-tarot-meanings",
              .title = {},
              .key = {}}},
        .citation = "Kept in the margins, 2026",
        .description = "What the guidebook left out.",
        .default_language = "en-GB",
        .translates = "org.example/esoterica/standard-tarot-notes-original",
        .copyright = "2026 Pixie Harris",
        .attribution = "Notes by Pixie Harris",
        .redistribution = sharing_terms::full,
        .derivation = sharing_terms::none,
        .tags = {"notes", "guidebook"},
        .work = commentary_work{
            .name = "Standard Tarot Meanings",
            .author = "T. Spade",
            .type = commentary_type::book,
            .type_name = "book",
            .publisher = "Standard Playing Cards, Inc",
            .published_date = "2019-04",
            .isbn = "978-0-00-000000-0",
            .url = "https://standard.example/meanings",
            .rights_status = "https://rightsstatements.org/vocab/InC/1.0/",
        },
    };

    CHECK(book.metadata() == expected);
    CHECK(book.metadata().effective_language() == "en-GB");
    CHECK(book.path().filename() == "full.toml");
}

TEST_CASE("every slot of a card is read", "[esoterica]")
{
    auto const book = load_fixture("full.toml");

    REQUIRE(book.cards().size() == 3);
    CHECK(book.cards()[0].id == card_id::standard_major(0));
    CHECK(book.cards()[1].id == card_id::custom_major("happy_squirrel"));
    CHECK(book.cards()[2].id == card_id::custom_minor("stars", "comet"));

    entry_content const expected{
        .passages =
            {{.key = "text", .value = "The Fool leaves.\n\nThe cliff stays."},
             {.key = "keywords", .value = strings{"leaving", "lightness"}},
             {.key = "advice.work", .value = "Pack less."},
             {.key = "reversed.advice.timing", .value = "Later than hoped."},
             {.key = "x_margin", .value = "See also the Moon."}},
        .symbols =
            {{.key = "little_dog",
              .text = strings{"It barks.", "It follows."},
              .label = "The Dog?",
              .artwork = "example"},
             {.key = "cliff", .text = "Where the picture ends.", .label = {}, .artwork = {}}},
        .artwork = {{.key = "example", .text = "Drawn from behind.", .label = "In this deck"}},
        .correspondences =
            {{.key = "number", .value = scalar{std::int64_t{0}}},
             {.key = "element",
              .value = std::vector<scalar>{std::string{"air"}, std::string{"spirit"}}},
             {.key = "x_weight", .value = scalar{1.5}},
             {.key = "x_numbered", .value = scalar{true}},
             {.key = "x_mixed",
              .value = std::vector<scalar>{std::int64_t{1}, 2.5, false, std::string{"three"}}},
             {.key = "hebrew.letter", .value = scalar{std::string{"aleph"}}}},
        .undefined_slots = {"x_audio"},
    };

    CHECK(book.cards()[0].content == expected);
}

TEST_CASE("every group family is read", "[esoterica]")
{
    auto const book = load_fixture("full.toml");

    strings keys;
    for (auto const& group : book.groups())
        keys.push_back(group.id.to_key());

    CHECK(
        keys == strings{
                    "all", "suits.cups", "arcana.major", "classes.court", "ranks.page",
                    "custom.lunar", "land.arcana/spread/celtic-cross#challenge"
                }
    );

    CHECK(group_of(book, group_family::all).content.passages.size() == 1);
    CHECK(group_of(book, group_family::suits, "cups").content.correspondences.size() == 1);
    CHECK(group_of(book, group_family::arcana, "major").content.passages.size() == 1);
    CHECK(group_of(book, group_family::classes, "court").content.symbols.size() == 1);
    CHECK(group_of(book, group_family::ranks, "page").content.artwork.size() == 1);

    auto const lunar = group_of(book, group_family::custom, "lunar");
    CHECK(
        lunar.cards == std::vector{
                           card_id::standard_major(18),
                           card_id::standard_minor(suit::cups, rank::queen),
                       }
    );
    CHECK(lunar.content.passages.size() == 1);
    CHECK(lunar.content.undefined_slots.empty());

    auto const spread =
        group_of(book, group_family::identified, "land.arcana/spread/celtic-cross#challenge");
    CHECK(spread.cards.empty());
    CHECK(spread.content.passages.size() == 1);
}

TEST_CASE("the finders answer nullopt for a target with no entry", "[esoterica]")
{
    auto const book = load_fixture("full.toml");

    CHECK(book.find_card(card_id::standard_major(0)) == book.cards()[0]);
    CHECK_FALSE(book.find_card(card_id::standard_major(1)));
    CHECK_FALSE(book.find_group({.family = group_family::suits, .member = "wands"}));
}

TEST_CASE("a commentary with no targets loads", "[esoterica]")
{
    auto const book = load_fixture("minimal.toml");

    CHECK(book.metadata().identifier == "example.cups/esoterica/cups-tarot-meanings");
    CHECK(book.metadata().type == commentary_type::unstated);
    CHECK_FALSE(book.metadata().type_name);
    CHECK(book.metadata().relation == work_relation::unstated);
    CHECK(book.metadata().redistribution == sharing_terms::unstated);
    CHECK_FALSE(book.metadata().work);
    CHECK(book.metadata().effective_language() == "en");
    CHECK(book.cards().empty());
    CHECK(book.groups().empty());
}

TEST_CASE("a translation loads like any other commentary", "[esoterica]")
{
    auto const book = load_fixture("translation.toml");

    CHECK(book.metadata().translates == "example.cups/esoterica/cups-tarot-meanings");
    CHECK(book.metadata().related.size() == 1);
    REQUIRE(book.cards().size() == 1);
    CHECK(book.cards()[0].content.correspondences.size() == 1);
}

TEST_CASE("commentaries compare by load, not by content", "[esoterica]")
{
    auto const first = load_fixture("minimal.toml");
    auto const copy = first;

    CHECK(first == copy);
    CHECK_FALSE(first == load_fixture("minimal.toml"));
}
