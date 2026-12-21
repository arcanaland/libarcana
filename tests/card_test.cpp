// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/card.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <format>
#include <vector>

using namespace arcana;

TEST_CASE("all 22 major arcana canonical ids round-trip", "[card]")
{
    for (int i = 0; i <= 21; ++i)
    {
        auto const text = std::format("major_arcana.{:02d}", i);
        auto const parsed = card_id::parse(text);
        REQUIRE(parsed.has_value());
        CHECK(parsed->cls == card_class::standard_major);
        CHECK(parsed->kind() == arcana_kind::major_arcana);
        CHECK(parsed->is_major());
        CHECK(parsed->number == i);
        CHECK_FALSE(parsed->is_custom());
        CHECK(parsed->to_canonical() == text);
    }
}

TEST_CASE("extended major arcana past the canonical twenty-two round-trip", "[card]")
{
    for (int i = 22; i <= max_extended_major_arcana_number; ++i)
    {
        auto const text = std::format("major_arcana.{:02d}", i);
        auto const parsed = card_id::parse(text);
        REQUIRE(parsed.has_value());
        CHECK(parsed->cls == card_class::standard_major);
        CHECK(parsed->is_major());
        CHECK_FALSE(parsed->is_custom());
        CHECK(parsed->number == i);
        CHECK(parsed->to_canonical() == text);
    }
}

TEST_CASE("all 56 minor arcana canonical ids round-trip", "[card]")
{
    constexpr std::array<suit, 4> suits{suit::wands, suit::cups, suit::swords, suit::pentacles};
    constexpr std::array<rank, 14> ranks{rank::ace,   rank::two, rank::three, rank::four,
                                         rank::five,  rank::six, rank::seven, rank::eight,
                                         rank::nine,  rank::ten, rank::page,  rank::knight,
                                         rank::queen, rank::king};

    for (auto const s : suits)
    {
        for (auto const r : ranks)
        {
            auto const text = std::format("minor_arcana.{}.{}", to_string(s), to_string(r));
            auto const parsed = card_id::parse(text);
            REQUIRE(parsed.has_value());
            CHECK(parsed->cls == card_class::standard_minor);
            CHECK(parsed->kind() == arcana_kind::minor_arcana);
            CHECK_FALSE(parsed->is_major());
            CHECK(parsed->standard_suit == s);
            CHECK(parsed->standard_rank == r);
            CHECK_FALSE(parsed->is_custom());
            CHECK(parsed->to_canonical() == text);
        }
    }
}

TEST_CASE("custom card ids round-trip and are marked custom", "[card]")
{
    auto const squirrel = card_id::parse("major_arcana.happy_squirrel");
    REQUIRE(squirrel.has_value());
    CHECK(squirrel->cls == card_class::custom_major);
    CHECK(squirrel->kind() == arcana_kind::major_arcana);
    CHECK(squirrel->is_major());
    CHECK(squirrel->is_custom());
    CHECK(squirrel->custom_id == "happy_squirrel");
    CHECK(squirrel->number == -1);
    CHECK(squirrel->to_canonical() == "major_arcana.happy_squirrel");

    auto const stars_ace = card_id::parse("minor_arcana.stars.ace");
    REQUIRE(stars_ace.has_value());
    CHECK(stars_ace->cls == card_class::custom_minor);
    CHECK(stars_ace->kind() == arcana_kind::minor_arcana);
    CHECK(stars_ace->is_custom());
    CHECK(stars_ace->suit_key == "stars");
    CHECK(stars_ace->custom_id == "ace");
    CHECK(stars_ace->to_canonical() == "minor_arcana.stars.ace");
}

TEST_CASE("key accessors", "[card]")
{
    auto const fool = card_id::standard_major(0);
    CHECK(major_key(fool) == "00");
    CHECK(suit_key(fool).empty());
    CHECK(rank_key(fool).empty());

    auto const squirrel = card_id::custom_major("happy_squirrel");
    CHECK(major_key(squirrel) == "happy_squirrel");
    CHECK(suit_key(squirrel).empty());
    CHECK(rank_key(squirrel).empty());

    auto const ace_of_cups = card_id::standard_minor(suit::cups, rank::ace);
    CHECK(major_key(ace_of_cups).empty());
    CHECK(suit_key(ace_of_cups) == "cups");
    CHECK(rank_key(ace_of_cups) == "ace");

    auto const stars_queen = card_id::custom_minor("stars", "queen");
    CHECK(major_key(stars_queen).empty());
    CHECK(suit_key(stars_queen) == "stars");
    CHECK(rank_key(stars_queen) == "queen");
}

TEST_CASE("to_canonical is composed from the key accessors", "[card]")
{
    for (int number = 0; number <= max_extended_major_arcana_number; ++number)
    {
        auto const id = card_id::standard_major(number);
        CHECK(id.to_canonical() == std::format("major_arcana.{}", major_key(id)));
    }

    auto const stars_ace = card_id::custom_minor("stars", "ace");
    CHECK(
        stars_ace.to_canonical() ==
        std::format("minor_arcana.{}.{}", suit_key(stars_ace), rank_key(stars_ace))
    );
}

TEST_CASE("card_class is the single discriminant the named constructors set", "[card]")
{
    CHECK(card_id::standard_major(0).cls == card_class::standard_major);
    CHECK(card_id::custom_major("happy_squirrel").cls == card_class::custom_major);
    CHECK(card_id::standard_minor(suit::wands, rank::ace).cls == card_class::standard_minor);
    CHECK(card_id::custom_minor("stars", "ace").cls == card_class::custom_minor);

    auto const custom = card_id::custom_minor("stars", "ace");
    CHECK(custom.number == -1);
    CHECK(custom.suit_key == "stars");
}

TEST_CASE("named constructors and equality agree with parsing", "[card]")
{
    CHECK(card_id::standard_major(0) == *card_id::parse("major_arcana.00"));
    CHECK(
        card_id::standard_minor(suit::wands, rank::ace) == *card_id::parse("minor_arcana.wands.ace")
    );
    CHECK(
        card_id::custom_major("happy_squirrel") == *card_id::parse("major_arcana.happy_squirrel")
    );
    CHECK(card_id::custom_minor("stars", "ace") == *card_id::parse("minor_arcana.stars.ace"));

    // A standard minor and a custom card that spell out differently never compare equal.
    CHECK_FALSE(
        card_id::standard_minor(suit::wands, rank::ace) == card_id::custom_minor("wands", "ace")
    );
}

TEST_CASE("malformed canonical ids", "[card]")
{
    // Past the two-digit key range
    CHECK_FALSE(card_id::parse("major_arcana.100").has_value());

    CHECK_FALSE(card_id::parse("minor_arcana.wands.Jack").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.wands.ace.ace").has_value());

    CHECK_FALSE(card_id::parse("nonsense").has_value());
    CHECK_FALSE(card_id::parse("").has_value());
    CHECK_FALSE(card_id::parse("major_arcana.").has_value());
    CHECK_FALSE(card_id::parse("major_arcana.The-Fool").has_value());
    CHECK_FALSE(card_id::parse("major_arcana.HappySquirrel").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.stars.").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.stars.Ace").has_value());

    // A custom name may not lead with a digit
    CHECK_FALSE(card_id::parse("major_arcana.1").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.7stars.ace").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.stars.2nd").has_value());
}

TEST_CASE("a canonical suit holding a custom rank parses as a custom minor", "[card]")
{
    auto const princess = card_id::parse("minor_arcana.cups.princess");
    REQUIRE(princess.has_value());
    CHECK(princess->cls == card_class::custom_minor);
    CHECK(princess->suit_key == "cups");
    CHECK(princess->custom_id == "princess");
    CHECK(princess->to_canonical() == "minor_arcana.cups.princess");
    CHECK(suit_key(*princess) == "cups");
    CHECK(rank_key(*princess) == "princess");

    auto const one = card_id::parse("minor_arcana.wands.one");
    REQUIRE(one.has_value());
    CHECK(*one == card_id::custom_minor("wands", "one"));
    CHECK(one->to_canonical() == "minor_arcana.wands.one");

    // Both canonical is always the standard minor, never a custom one
    CHECK(card_id::parse("minor_arcana.cups.ace")->cls == card_class::standard_minor);
}

TEST_CASE("reserved canonical keys are not custom names in a card id", "[card]")
{
    CHECK_FALSE(card_id::parse("major_arcana.wands").has_value());
    CHECK_FALSE(card_id::parse("major_arcana.minor_arcana").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.ace.ace").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.stars.wands").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.cups.wands").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.major_arcana.ace").has_value());

    // A canonical rank is legal in any suit
    auto const stars_ace = card_id::parse("minor_arcana.stars.ace");
    REQUIRE(stars_ace.has_value());
    CHECK(*stars_ace == card_id::custom_minor("stars", "ace"));
}

TEST_CASE("name_template is a legal major key but not a suit or rank key", "[card]")
{
    auto const major = card_id::parse("major_arcana.name_template");
    REQUIRE(major.has_value());
    CHECK(*major == card_id::custom_major("name_template"));

    CHECK_FALSE(card_id::parse("minor_arcana.name_template.ace").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.stars.name_template").has_value());
    CHECK_FALSE(card_id::parse("minor_arcana.cups.name_template").has_value());
}

TEST_CASE("custom names exclude the reserved canonical keys", "[card]")
{
    for (auto const reserved :
         {"major_arcana", "minor_arcana", "wands", "cups", "swords", "pentacles", "ace", "ten",
          "page", "knight", "queen", "king"})
    {
        INFO(reserved);
        CHECK_FALSE(is_custom_name(reserved));
        CHECK(is_valid_identifier(reserved));
    }

    // Positional, so not this function's business
    CHECK(is_custom_name("name_template"));
    CHECK(is_custom_name("princess"));
}

TEST_CASE("a bare card id is a card reference to the default variant", "[card]")
{
    auto const bare = card_reference::parse("major_arcana.06");
    REQUIRE(bare.has_value());
    CHECK(bare->card == card_id::standard_major(6));
    CHECK_FALSE(bare->variant_key.has_value());
    CHECK(bare->to_canonical() == "major_arcana.06");

    auto const princess = card_reference::parse("minor_arcana.cups.princess");
    REQUIRE(princess.has_value());
    CHECK(princess->card == card_id::custom_minor("cups", "princess"));
}

TEST_CASE("a card reference carries its variant key", "[card]")
{
    auto const lovers = card_reference::parse("major_arcana.06:two_women");
    REQUIRE(lovers.has_value());
    CHECK(lovers->card == card_id::standard_major(6));
    CHECK(lovers->variant_key == "two_women");
    CHECK(lovers->to_canonical() == "major_arcana.06:two_women");

    CHECK(
        *card_reference::parse("minor_arcana.stars.ace:gilded") ==
        card_reference{.card = card_id::custom_minor("stars", "ace"), .variant_key = "gilded"}
    );
}

TEST_CASE("malformed card references", "[card]")
{
    for (auto const text :
         {"major_arcana.06:cups", "major_arcana.06:two:women", "major_arcana.06:", ":two_women",
          ":", "", "major_arcana.06:Two", "major_arcana.06:2nd", "minor_arcana.stars.wands:x"})
    {
        INFO(text);
        auto const parsed = card_reference::parse(text);
        REQUIRE_FALSE(parsed.has_value());
        CHECK(parsed.error().code == error_code::parse_error);
    }
}

TEST_CASE("custom names reject a leading digit that identifiers allow", "[card]")
{
    CHECK(is_custom_name("happy_squirrel"));
    CHECK(is_custom_name("s7"));
    CHECK_FALSE(is_custom_name("7s"));
    CHECK_FALSE(is_custom_name(""));
    CHECK_FALSE(is_custom_name("Nope"));

    // The looser predicate keeps its documented meaning
    CHECK(is_valid_identifier("7s"));
}

namespace
{

card_image raster(int height)
{
    return {
        .source_dir = std::format("h{}", height),
        .path = std::format("h{}/major_arcana/00.png", height),
        .kind = image_kind::raster,
        .height = height,
    };
}

card_image ansi(int lines)
{
    return {
        .source_dir = std::format("ansi{}", lines),
        .path = std::format("ansi{}/major_arcana/00.ansi", lines),
        .kind = image_kind::ansi,
        .lines = lines,
    };
}

card_image scalable()
{
    return {
        .source_dir = "scalable",
        .path = "scalable/major_arcana/00.svg",
        .kind = image_kind::scalable,
    };
}

card card_with(std::vector<card_image> images)
{
    card c;
    c.id = card_id::standard_major(0);
    c.images = std::move(images);
    return c;
}

}  // namespace

TEST_CASE("best_raster_for_height picks the smallest that meets the target", "[card]")
{
    auto const c = card_with({raster(750), raster(1200), raster(2400)});

    auto const best = c.best_raster_for_height(1000);
    REQUIRE(best.has_value());
    CHECK(best->height == 1200);
    CHECK(best->source_dir == "h1200");

    CHECK(c.best_raster_for_height(2400)->height == 2400);
    CHECK(c.best_raster_for_height(10)->height == 750);
}

TEST_CASE("an image of no size is the last resort", "[card]")
{
    auto sizeless = raster(750);
    sizeless.height.reset();
    sizeless.source_dir.clear();

    CHECK(card_with({sizeless, raster(750)}).best_raster_for_height(2000)->height == 750);
    CHECK(card_with({sizeless}).best_raster_for_height(2000)->source_dir.empty());
}

TEST_CASE("best_raster_for_height falls back to the largest available", "[card]")
{
    auto const c = card_with({raster(750), raster(1200)});

    auto const best = c.best_raster_for_height(3000);
    REQUIRE(best.has_value());
    CHECK(best->height == 1200);
}

TEST_CASE("best_ansi_for_lines prefers the largest that fits", "[card]")
{
    auto const c = card_with({ansi(16), ansi(32), ansi(64)});

    auto const best = c.best_ansi_for_lines(40);
    REQUIRE(best.has_value());
    CHECK(best->lines == 32);
    CHECK(best->source_dir == "ansi32");

    CHECK(c.best_ansi_for_lines(64)->lines == 64);

    // why is your terminal so short friendo
    CHECK(c.best_ansi_for_lines(10)->lines == 16);
}

TEST_CASE("the three families never answer for each other", "[card]")
{
    auto const ansi_only = card_with({ansi(32)});
    CHECK_FALSE(ansi_only.best_raster_for_height(32).has_value());
    CHECK_FALSE(ansi_only.scalable_image().has_value());
    CHECK(ansi_only.best_ansi_for_lines(32).has_value());

    auto const raster_only = card_with({raster(1200)});
    CHECK_FALSE(raster_only.best_ansi_for_lines(1200).has_value());
    CHECK_FALSE(raster_only.scalable_image().has_value());

    auto const scalable_only = card_with({scalable()});
    CHECK_FALSE(scalable_only.best_raster_for_height(1200).has_value());
    CHECK_FALSE(scalable_only.best_ansi_for_lines(32).has_value());
    REQUIRE(scalable_only.scalable_image().has_value());
    CHECK(scalable_only.scalable_image()->source_dir == "scalable");

    // A card with no images at all answers nullopt three times rather than misreporting.
    CHECK_FALSE(card{}.best_raster_for_height(1200).has_value());
    CHECK_FALSE(card{}.best_ansi_for_lines(32).has_value());
    CHECK_FALSE(card{}.scalable_image().has_value());
}

TEST_CASE("the library ranks families but does not choose between them", "[card]")
{
    auto const both = card_with({scalable(), raster(1200)});
    auto const prefer_svg =
        both.scalable_image().or_else([&] { return both.best_raster_for_height(400); });
    REQUIRE(prefer_svg.has_value());
    CHECK(prefer_svg->kind == image_kind::scalable);

    // Same one-liner on a deck with no SVG falls through
    auto const no_svg = card_with({raster(1200)});
    auto const fell_through =
        no_svg.scalable_image().or_else([&] { return no_svg.best_raster_for_height(400); });
    REQUIRE(fell_through.has_value());
    CHECK(fell_through->kind == image_kind::raster);

    CHECK(card_with({raster(1200)}).canonical_id() == "major_arcana.00");
}
