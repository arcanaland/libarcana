// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// What a deck's surrogate/ root loads as

#include "temp_dir.hpp"

#include <arcana/card.hpp>
#include <arcana/deck.hpp>
#include <arcana/loader.hpp>
#include <arcana/surrogate.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

using arcana::card;
using arcana::card_image;
using arcana::image_kind;
using arcana::rgb8;

namespace
{

arcana::deck load_fixture(std::string_view name)
{
    auto loaded = arcana::load_deck(std::filesystem::path{FIXTURES_DIR} / "loader" / name);
    REQUIRE(loaded.has_value());
    return *std::move(loaded);
}

card const& card_of(arcana::deck const& d, std::string_view canonical)
{
    auto const at = std::ranges::find_if(
        d.cards(), [canonical](card const& c) { return c.canonical_id() == canonical; }
    );

    REQUIRE(at != d.cards().end());
    return *at;
}

std::size_t surrogate_count(card const& c)
{
    return static_cast<std::size_t>(
        std::ranges::count(c.images, image_kind::surrogate, &card_image::kind)
    );
}

}  // namespace

TEST_CASE("every surrogate file is a card image", "[loader][v2][surrogate]")
{
    auto const d = load_fixture("surrogate-deck");

    for (auto const* canonical :
         {"major_arcana.00", "major_arcana.01", "major_arcana.02", "major_arcana.03",
          "minor_arcana.wands.ace", "minor_arcana.stars.ace"})
    {
        INFO(canonical);
        auto const& c = card_of(d, canonical);

        REQUIRE(c.images.size() == 1);
        CHECK(c.images[0].kind == image_kind::surrogate);
        CHECK(c.images[0].source_dir == "surrogate");
        CHECK(c.images[0].path.extension() == ".toml");
        CHECK_FALSE(c.images[0].variant_key.has_value());
        CHECK(c.images[0].surrogate.has_value());
    }

    // A default and a variant
    CHECK(card_of(d, "major_arcana.06").images.size() == 2);

    // Nothing else has an image
    CHECK(card_of(d, "major_arcana.04").images.empty());
    CHECK(card_of(d, "minor_arcana.cups.king").images.empty());
}

TEST_CASE("a surrogate's palette and weights read back exactly", "[loader][v2][surrogate]")
{
    auto const d = load_fixture("surrogate-deck");

    auto const fool = card_of(d, "major_arcana.00").surrogate();
    REQUIRE(fool.has_value());
    CHECK(
        fool->palette == std::vector<rgb8>{
                             {.r = 0xe8, .g = 0xd5, .b = 0xa3},
                             {.r = 0x2b, .g = 0x4a, .b = 0x6f},
                             {.r = 0x8c, .g = 0x3b, .b = 0x2e},
                             {.r = 0xd9, .g = 0xd2, .b = 0xc4},
                         }
    );
    CHECK(fool->palette_weights == std::vector<double>{0.41, 0.27, 0.18, 0.14});
    CHECK(fool->thumbhash == "1QcSHQRnh493V4dIh4eXh1h4kJUI");

    auto const palette_only = card_of(d, "major_arcana.01").surrogate();
    REQUIRE(palette_only.has_value());
    CHECK(palette_only->palette.size() == 2);
    CHECK(palette_only->palette_weights.empty());
    CHECK_FALSE(palette_only->thumbhash.has_value());

    auto const thumbhash_only = card_of(d, "major_arcana.02").surrogate();
    REQUIRE(thumbhash_only.has_value());
    CHECK(thumbhash_only->palette.empty());
    CHECK(thumbhash_only->thumbhash == "HBkSHYSIeHiPiHh8eJd4eTN0EEQG");

    auto const empty = card_of(d, "major_arcana.03").surrogate();
    REQUIRE(empty.has_value());
    CHECK(*empty == arcana::surrogate_file{});
}

TEST_CASE("a variant's surrogate is its own", "[loader][v2][surrogate][variants]")
{
    auto const d = load_fixture("surrogate-deck");
    auto const& lovers = card_of(d, "major_arcana.06");

    CHECK(lovers.variant_keys() == std::vector<std::string>{"two_women"});

    auto const plain = lovers.surrogate();
    auto const two_women = lovers.surrogate("two_women");
    REQUIRE(plain.has_value());
    REQUIRE(two_women.has_value());

    CHECK(*plain != *two_women);
    CHECK(plain->palette.front() == rgb8{.r = 0x4b, .g = 0x6b, .b = 0x3c});
    CHECK(two_women->palette.front() == rgb8{.r = 0xb0, .g = 0x4a, .b = 0x5a});
    CHECK(two_women->palette_weights == std::vector<double>{0.625, 0.375});

    // A key the card lacks falls back to the default, as the other accessors do
    CHECK(lovers.surrogate("absent") == plain);
}

TEST_CASE("a custom suit found only under surrogate/ is a suit", "[loader][v2][surrogate]")
{
    auto const d = load_fixture("surrogate-deck");

    auto const stars = d.cards_in_suit("stars");
    REQUIRE(stars.size() == 1);
    REQUIRE(stars.front().surrogate().has_value());
    CHECK(stars.front().surrogate()->palette.front() == rgb8{.r = 0x10, .g = 0x1c, .b = 0x3d});
}

TEST_CASE("a back with only a surrogate has no image", "[loader][v2][surrogate][backs]")
{
    auto const d = load_fixture("surrogate-deck");

    REQUIRE(d.card_backs().size() == 1);
    auto const& classic = d.card_backs().front();

    CHECK(classic.id == "classic");
    CHECK_FALSE(classic.declared);
    CHECK(classic.image.empty());
    CHECK(classic.image_ref.empty());
    REQUIRE(classic.surrogate.has_value());
    CHECK(classic.surrogate->palette_weights == std::vector<double>{0.7, 0.3});
}

TEST_CASE("a deck of surrogates is a surrogate deck", "[loader][v2][surrogate]")
{
    CHECK(load_fixture("surrogate-deck").is_surrogate_deck());
}

TEST_CASE("artwork wins over a surrogate for the same card", "[loader][v2][surrogate]")
{
    auto const d = load_fixture("surrogate-mixed-deck");
    auto const& fool = card_of(d, "major_arcana.00");

    CHECK(fool.images.size() == 2);
    CHECK(surrogate_count(fool) == 1);

    auto const scalable = fool.scalable_image();
    REQUIRE(scalable.has_value());
    CHECK(scalable->kind == image_kind::scalable);
    CHECK(scalable->path.extension() == ".svg");

    for (auto const& image : fool.images)
        if (image.kind != image_kind::surrogate)
            CHECK_FALSE(image.surrogate.has_value());

    CHECK_FALSE(fool.best_raster_for_height(600).has_value());
    CHECK_FALSE(fool.best_ansi_for_lines(32).has_value());

    auto const surrogate = fool.surrogate();
    REQUIRE(surrogate.has_value());
    CHECK(surrogate->palette == std::vector<rgb8>{{.r = 0xe8, .g = 0xd5, .b = 0xa3}});

    CHECK_FALSE(d.is_surrogate_deck());
}

TEST_CASE("a surrogate file that does not read still lists the image", "[loader][v2][surrogate]")
{
    arcana_test::temp_dir const dir;
    dir.write(
        "deck.toml", "[deck]\nschema_version = \"2.0\"\nname = \"Broken\"\nversion = \"1.0\"\n"
    );
    dir.write("surrogate/major_arcana/00.toml", "palette = [\"#E8D5A3\"]\n");
    dir.write("surrogate/major_arcana/01.toml", "palette_snapped = [\"wheat\"]\n");
    dir.write("surrogate/card_backs/classic.toml", "palette = [");

    auto const loaded = arcana::load_deck(dir.path());
    REQUIRE(loaded.has_value());

    for (auto const* canonical : {"major_arcana.00", "major_arcana.01"})
    {
        INFO(canonical);
        auto const& c = card_of(*loaded, canonical);
        REQUIRE(c.images.size() == 1);
        CHECK(c.images[0].kind == image_kind::surrogate);
        CHECK_FALSE(c.images[0].surrogate.has_value());
        CHECK_FALSE(c.surrogate().has_value());
    }

    REQUIRE(loaded->card_backs().size() == 1);
    CHECK(loaded->card_backs().front().id == "classic");
    CHECK_FALSE(loaded->card_backs().front().surrogate.has_value());

    CHECK(loaded->is_surrogate_deck());
}

TEST_CASE("a 1.x deck gets no surrogates", "[loader][v1][surrogate]")
{
    arcana_test::temp_dir const dir;
    dir.write(
        "deck.toml",
        "[deck]\nid = \"old\"\nschema_version = \"1.0\"\nname = \"Old\"\nversion = \"1.0\"\n"
    );
    dir.write("surrogate/major_arcana/00.toml", "palette = [\"#e8d5a3\"]\n");
    dir.write("surrogate/card_backs/classic.toml", "palette = [\"#e8d5a3\"]\n");

    auto const loaded = arcana::load_deck(dir.path());
    REQUIRE(loaded.has_value());

    for (auto const& c : loaded->cards())
    {
        INFO(c.canonical_id());
        CHECK(surrogate_count(c) == 0);
    }

    CHECK(loaded->card_backs().empty());
    CHECK_FALSE(loaded->is_surrogate_deck());
}

TEST_CASE("no reference deck is a surrogate deck", "[loader][surrogate][reference-decks]")
{
    std::string const dir = REFERENCE_DECKS_DIR;
    if (dir.empty())
        SKIP("configured with ARCANA_FETCH_REFERENCE_DECKS=OFF");

    std::size_t seen = 0;
    std::error_code ec;
    for (auto const& entry : std::filesystem::directory_iterator(dir, ec))
    {
        if (!std::filesystem::exists(entry.path() / "deck.toml"))
            continue;

        INFO(entry.path().filename().string());
        auto const loaded = arcana::load_deck(entry.path());
        REQUIRE(loaded.has_value());
        CHECK_FALSE(loaded->is_surrogate_deck());
        ++seen;
    }

    CHECK(seen >= 4);
}
