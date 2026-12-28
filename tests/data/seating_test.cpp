// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/seating.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string_view>
#include <utility>

using arcana::card_id;
using arcana::rank;
using arcana::seat_card;
using arcana::seating_outcome;
using arcana::suit;

namespace
{

constexpr std::string_view rws = "land.arcana/pattern/rider-waite-smith";
constexpr std::string_view tdm = "land.arcana/pattern/tarot-de-marseille";
constexpr std::string_view thoth = "land.arcana/pattern/thoth";
constexpr std::string_view unknown = "example.cups/pattern/courtly";

}  // namespace

TEST_CASE("an undeclared pattern leaves the card where it was written", "[seating]")
{
    auto const strength = card_id::standard_major(8);

    for (auto const& [source, deck] :
         {std::pair{std::string_view{}, rws}, {rws, std::string_view{}}, {"", ""}})
    {
        auto const seated = seat_card(strength, source, deck);
        CHECK(seated.outcome == seating_outcome::undeclared);
        CHECK(seated.at == strength);
    }
}

TEST_CASE("equal patterns agree without moving anything", "[seating]")
{
    auto const seated = seat_card(card_id::standard_major(8), tdm, tdm);

    CHECK(seated.outcome == seating_outcome::agree);
    CHECK(seated.at == card_id::standard_major(8));
}

TEST_CASE("patterns compare by string equality", "[seating]")
{
    auto const seated =
        seat_card(card_id::standard_major(8), rws, "land.arcana/pattern/Rider-Waite-Smith");

    CHECK(seated.outcome == seating_outcome::unknown_pair);
}

TEST_CASE("Rider-Waite-Smith exchanges 08 and 11 with Marseille and Thoth", "[seating]")
{
    for (auto const& [source, deck] : {std::pair{rws, tdm}, {tdm, rws}, {rws, thoth}, {thoth, rws}})
    {
        INFO(source << " -> " << deck);

        auto const eight = seat_card(card_id::standard_major(8), source, deck);
        CHECK(eight.outcome == seating_outcome::reseated);
        CHECK(eight.at == card_id::standard_major(11));

        auto const eleven = seat_card(card_id::standard_major(11), source, deck);
        CHECK(eleven.outcome == seating_outcome::reseated);
        CHECK(eleven.at == card_id::standard_major(8));
    }
}

TEST_CASE("Marseille and Thoth are a known pair that moves nothing", "[seating]")
{
    for (auto const& [source, deck] : {std::pair{tdm, thoth}, {thoth, tdm}})
    {
        INFO(source << " -> " << deck);

        for (int number = 0; number <= arcana::max_canonical_major_arcana_number; ++number)
        {
            auto const major = card_id::standard_major(number);
            auto const seated = seat_card(major, source, deck);
            CHECK(seated.outcome == seating_outcome::reseated);
            CHECK(seated.at == major);
        }
    }
}

TEST_CASE("swapping the patterns gives the inverse", "[seating]")
{
    for (auto const& from : {rws, tdm, thoth})
    {
        for (auto const& to : {rws, tdm, thoth})
        {
            INFO(from << " -> " << to);

            for (int number = 0; number <= arcana::max_canonical_major_arcana_number; ++number)
            {
                auto const major = card_id::standard_major(number);
                CHECK(seat_card(seat_card(major, from, to).at, to, from).at == major);
            }
        }
    }
}

TEST_CASE("a known pair leaves the cards it does not move in place", "[seating]")
{
    auto const fool = card_id::standard_major(0);
    auto const queen = card_id::standard_minor(suit::cups, rank::queen);

    auto const seated_fool = seat_card(fool, rws, tdm);
    CHECK(seated_fool.outcome == seating_outcome::reseated);
    CHECK(seated_fool.at == fool);

    auto const seated_queen = seat_card(queen, tdm, rws);
    CHECK(seated_queen.outcome == seating_outcome::reseated);
    CHECK(seated_queen.at == queen);
}

TEST_CASE("an unknown pair leaves the card in place and says so", "[seating]")
{
    auto const strength = card_id::standard_major(8);

    for (auto const& [source, deck] : {std::pair{rws, unknown}, {unknown, tdm}})
    {
        auto const seated = seat_card(strength, source, deck);
        CHECK(seated.outcome == seating_outcome::unknown_pair);
        CHECK(seated.at == strength);
    }
}
