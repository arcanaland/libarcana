// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <card_groups.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <utility>
#include <vector>

using arcana::card_id;
using arcana::rank;
using arcana::suit;
using arcana::data::builtin_family;
using arcana::data::builtin_group;
using arcana::data::builtin_group_from;
using arcana::data::groups_of;
using arcana::data::members_of;

namespace
{

builtin_group group(builtin_family family, std::string member = {})
{
    return {.family = family, .member = std::move(member)};
}

}  // namespace

TEST_CASE("builtin_group_from admits each family's members", "[card_groups]")
{
    CHECK(builtin_group_from("all", "") == group(builtin_family::all));
    CHECK(builtin_group_from("arcana", "major") == group(builtin_family::arcana, "major"));
    CHECK(builtin_group_from("arcana", "minor") == group(builtin_family::arcana, "minor"));
    CHECK(builtin_group_from("classes", "pip") == group(builtin_family::classes, "pip"));
    CHECK(builtin_group_from("classes", "court") == group(builtin_family::classes, "court"));
    CHECK(builtin_group_from("suits", "wands") == group(builtin_family::suits, "wands"));
    CHECK(builtin_group_from("suits", "stars") == group(builtin_family::suits, "stars"));
    CHECK(builtin_group_from("ranks", "page") == group(builtin_family::ranks, "page"));
    CHECK(builtin_group_from("ranks", "comet") == group(builtin_family::ranks, "comet"));
}

TEST_CASE("builtin_group_from rejects anything a family does not admit", "[card_groups]")
{
    CHECK_FALSE(builtin_group_from("arcana", "middle"));
    CHECK_FALSE(builtin_group_from("arcana", ""));
    CHECK_FALSE(builtin_group_from("classes", "trump"));
    CHECK_FALSE(builtin_group_from("all", "x"));
    CHECK_FALSE(builtin_group_from("suits", ""));
    CHECK_FALSE(builtin_group_from("suits", "9lives"));
    CHECK_FALSE(builtin_group_from("ranks", "Page"));

    // custom's membership is the source's, not the deck's
    CHECK_FALSE(builtin_group_from("custom", "x"));
    CHECK_FALSE(builtin_group_from("spreads", "x"));
}

TEST_CASE("a major arcanum is in all and arcana.major only", "[card_groups]")
{
    std::vector<builtin_group> const expected{
        group(builtin_family::all), group(builtin_family::arcana, "major")
    };

    CHECK(groups_of(card_id::standard_major(0)) == expected);
    CHECK(groups_of(card_id::standard_major(42)) == expected);
    CHECK(groups_of(card_id::custom_major("happy_squirrel")) == expected);
}

TEST_CASE("a minor arcanum's groups come in a fixed order", "[card_groups]")
{
    CHECK(
        groups_of(card_id::standard_minor(suit::cups, rank::three)) ==
        std::vector<builtin_group>{
            group(builtin_family::all),
            group(builtin_family::arcana, "minor"),
            group(builtin_family::classes, "pip"),
            group(builtin_family::suits, "cups"),
            group(builtin_family::ranks, "three"),
        }
    );

    CHECK(
        groups_of(card_id::standard_minor(suit::swords, rank::queen)) ==
        std::vector<builtin_group>{
            group(builtin_family::all),
            group(builtin_family::arcana, "minor"),
            group(builtin_family::classes, "court"),
            group(builtin_family::suits, "swords"),
            group(builtin_family::ranks, "queen"),
        }
    );
}

TEST_CASE("a rank is classed by its key, whatever the suit", "[card_groups]")
{
    CHECK(
        groups_of(card_id::custom_minor("stars", "ace")) ==
        std::vector<builtin_group>{
            group(builtin_family::all),
            group(builtin_family::arcana, "minor"),
            group(builtin_family::classes, "pip"),
            group(builtin_family::suits, "stars"),
            group(builtin_family::ranks, "ace"),
        }
    );

    // A custom rank is in neither class
    CHECK(
        groups_of(card_id::custom_minor("stars", "comet")) ==
        std::vector<builtin_group>{
            group(builtin_family::all),
            group(builtin_family::arcana, "minor"),
            group(builtin_family::suits, "stars"),
            group(builtin_family::ranks, "comet"),
        }
    );
}

TEST_CASE("members_of keeps the deck's order", "[card_groups]")
{
    std::vector<card_id> const deck{
        card_id::standard_major(0),
        card_id::custom_minor("stars", "ace"),
        card_id::standard_minor(suit::cups, rank::three),
        card_id::standard_major(42),
        card_id::custom_minor("stars", "comet"),
        card_id::custom_major("happy_squirrel"),
        card_id::standard_minor(suit::swords, rank::queen),
    };

    CHECK(members_of(group(builtin_family::all), deck) == deck);

    CHECK(
        members_of(group(builtin_family::arcana, "major"), deck) ==
        std::vector<card_id>{deck[0], deck[3], deck[5]}
    );

    CHECK(
        members_of(group(builtin_family::classes, "pip"), deck) ==
        std::vector<card_id>{deck[1], deck[2]}
    );

    CHECK(
        members_of(group(builtin_family::classes, "court"), deck) == std::vector<card_id>{deck[6]}
    );

    CHECK(
        members_of(group(builtin_family::suits, "stars"), deck) ==
        std::vector<card_id>{deck[1], deck[4]}
    );

    CHECK(members_of(group(builtin_family::ranks, "ace"), deck) == std::vector<card_id>{deck[1]});

    CHECK(members_of(group(builtin_family::suits, "wands"), deck).empty());
}
