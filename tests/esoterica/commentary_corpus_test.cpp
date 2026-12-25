// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/card.hpp>
#include <arcana/esoterica/commentary.hpp>
#include <arcana/esoterica/loader.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

using namespace arcana::esoterica;
using namespace std::string_view_literals;

using arcana::card_id;

namespace
{

commentary load_corpus(std::string_view relative)
{
    std::filesystem::path const root{ESOTERICA_COMMENTARIES_DIR};
    if (root.empty())
        SKIP("configured with ARCANA_FETCH_ESOTERICA_COMMENTARIES=OFF");

    auto loaded = load_commentary(root / relative);
    if (!loaded)
        FAIL(loaded.error().message);

    return *loaded;
}

template <typename Predicate>
std::ptrdiff_t count_cards(commentary const& book, Predicate matches)
{
    return std::ranges::count_if(
        book.cards(), [&matches](card_entry const& card) { return matches(card.content); }
    );
}

bool nothing_undefined(commentary const& book)
{
    auto const none = [](auto const& entry) { return entry.content.undefined_slots.empty(); };
    return std::ranges::all_of(book.cards(), none) && std::ranges::all_of(book.groups(), none);
}

}  // namespace

TEST_CASE("Waite's Pictorial Key loads whole", "[esoterica]")
{
    auto const book =
        load_corpus("sources/waite/dist/waite-the-pictorial-key-to-the-tarot-1910.toml");

    CHECK(book.metadata().author == "Arthur Edward Waite");
    CHECK(book.metadata().relation == work_relation::transcribes);
    CHECK(book.cards().size() == 78);
    CHECK(book.groups().size() == 16);
    CHECK(nothing_undefined(book));

    CHECK(
        std::ranges::any_of(
            book.metadata().related, [](commentary_relation const& row)
            { return row.rel == commentary_rel::about && row.key == "received"; }
        )
    );

    CHECK(
        count_cards(
            book, [](entry_content const& content)
            { return std::ranges::contains(content.artwork, "received"sv, &artwork_note::key); }
        ) == 22
    );
    CHECK(
        count_cards(
            book,
            [](entry_content const& content)
            {
                return std::ranges::contains(
                    content.passages, "reversed.advice.fortune_telling"sv, &passage::key
                );
            }
        ) == 77
    );
}

TEST_CASE("McElroy's guide loads whole", "[esoterica]")
{
    auto const book =
        load_corpus("sources/mcelroy/dist/mcelroy-a-guide-to-tarot-card-meanings-2014.toml");

    CHECK(book.metadata().author == "Mark McElroy");
    CHECK(book.cards().size() == 78);
    CHECK(book.groups().size() == 8);
    CHECK(nothing_undefined(book));

    auto const fool = book.find_card(card_id::standard_major(0));
    REQUIRE(fool);

    std::vector<std::string> symbols;
    for (auto const& one : fool->content.symbols)
        symbols.push_back(one.key);
    CHECK(
        symbols == std::vector<std::string>{
                       "the_jester", "the_beggar", "the_animal_familiar", "the_cliff", "possessions"
                   }
    );

    REQUIRE_FALSE(fool->content.correspondences.empty());
    CHECK(
        fool->content.correspondences.front() ==
        correspondence{.key = "number", .value = scalar{std::int64_t{0}}}
    );
}
