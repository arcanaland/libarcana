// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Writing card and card back artwork where discovery finds it

#include "temp_dir.hpp"

#include <arcana/assets.hpp>
#include <arcana/card.hpp>
#include <arcana/deck.hpp>
#include <arcana/error.hpp>
#include <arcana/loader.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using arcana::card_id;
using arcana::card_reference;
using arcana::error_code;
using arcana::write_card_back_image;
using arcana::write_card_image;
using arcana_test::temp_dir;

namespace fs = std::filesystem;

namespace
{

temp_dir make_deck()
{
    temp_dir deck;
    deck.write("deck.toml", R"([deck]
schema_version = "2.0"
name = "Example Tarot"
version = "1.0"
identifier = "org.example/deck/example-tarot"
)");

    return deck;
}

// A source file outside the deck
fs::path source_file(temp_dir const& dir, std::string_view name, std::string_view bytes = "art")
{
    dir.write(name, bytes);
    return dir.path() / name;
}

std::string read_all(fs::path const& path)
{
    std::ifstream in{path, std::ios::binary};
    return {std::istreambuf_iterator<char>{in}, {}};
}

// Every path under `root`, relative to it
std::vector<std::string> tree_of(fs::path const& root)
{
    std::vector<std::string> found;
    for (auto const& entry : fs::recursive_directory_iterator(root))
        found.push_back(fs::relative(entry.path(), root).generic_string());

    std::ranges::sort(found);
    return found;
}

card_reference ref(std::string_view text)
{
    auto parsed = card_reference::parse(text);
    REQUIRE(parsed.has_value());
    return *parsed;
}

arcana::card card_in(fs::path const& root, std::string_view canonical)
{
    auto const deck = arcana::load_deck(root);
    REQUIRE(deck.has_value());

    auto const id = card_id::parse(canonical);
    REQUIRE(id.has_value());

    auto found = deck->find_card(*id);
    REQUIRE(found.has_value());
    return *found;
}

}  // namespace

TEST_CASE("a written card image is the one discovery finds", "[assets][write]")
{
    auto const deck = make_deck();
    temp_dir const sources;
    auto const png = source_file(sources, "lovers.png", "lovers");

    auto const written = write_card_image(deck.path(), "h1200", ref("major_arcana.06"), png);
    REQUIRE(written.has_value());
    CHECK(*written == deck.path() / "h1200/major_arcana/06.png");
    CHECK(read_all(*written) == "lovers");

    auto const lovers = card_in(deck.path(), "major_arcana.06");
    auto const image = lovers.best_raster_for_height(1200);
    REQUIRE(image.has_value());
    CHECK(image->path == *written);
    CHECK(image->height == 1200);
}

TEST_CASE("a written variant image belongs to its variant", "[assets][write]")
{
    auto const deck = make_deck();
    temp_dir const sources;
    auto const svg = source_file(sources, "two_women.svg", "<svg/>");

    auto const written =
        write_card_image(deck.path(), "scalable", ref("major_arcana.06:two_women"), svg);
    REQUIRE(written.has_value());
    CHECK(*written == deck.path() / "scalable/major_arcana/06.two_women.svg");

    auto const lovers = card_in(deck.path(), "major_arcana.06");
    CHECK(lovers.variant_keys() == std::vector<std::string>{"two_women"});

    auto const image = lovers.scalable_image("two_women");
    REQUIRE(image.has_value());
    CHECK(image->path == *written);
    CHECK(image->variant_key == "two_women");
}

TEST_CASE("a minor's image goes under its suit", "[assets][write]")
{
    auto const deck = make_deck();
    temp_dir const sources;
    auto const art = source_file(sources, "princess.ANS", "ansi");

    auto const written =
        write_card_image(deck.path(), "ansi32", ref("minor_arcana.cups.princess"), art);
    REQUIRE(written.has_value());

    // The extension is written lowercased
    CHECK(*written == deck.path() / "ansi32/minor_arcana/cups/princess.ans");

    auto const princess = card_in(deck.path(), "minor_arcana.cups.princess");
    auto const image = princess.best_ansi_for_lines(32);
    REQUIRE(image.has_value());
    CHECK(image->path == *written);
}

TEST_CASE("a written card back image is the one the design resolves to", "[assets][write]")
{
    auto const deck = make_deck();
    temp_dir const sources;
    auto const png = source_file(sources, "Back.PNG", "back");

    auto const written = write_card_back_image(deck.path(), "h750", "classic", png);
    REQUIRE(written.has_value());
    CHECK(*written == deck.path() / "h750/card_backs/classic.png");

    auto const loaded = arcana::load_deck(deck.path());
    REQUIRE(loaded.has_value());
    REQUIRE(loaded->card_backs().size() == 1);
    CHECK(loaded->card_backs().front().id == "classic");
    CHECK(loaded->card_backs().front().image == *written);
}

TEST_CASE("writing again replaces the file but not another format", "[assets][write]")
{
    auto const deck = make_deck();
    temp_dir const sources;

    auto const webp = source_file(sources, "old.webp", "old");
    REQUIRE(write_card_image(deck.path(), "h1200", ref("major_arcana.00"), webp).has_value());

    auto const first = source_file(sources, "first.png", "first");
    auto const second = source_file(sources, "second.png", "second");
    REQUIRE(write_card_image(deck.path(), "h1200", ref("major_arcana.00"), first).has_value());

    auto const written = write_card_image(deck.path(), "h1200", ref("major_arcana.00"), second);
    REQUIRE(written.has_value());
    CHECK(read_all(*written) == "second");

    CHECK(
        tree_of(deck.path()) == std::vector<std::string>{
                                    "deck.toml",
                                    "h1200",
                                    "h1200/major_arcana",
                                    "h1200/major_arcana/00.png",
                                    "h1200/major_arcana/00.webp",
                                }
    );
}

TEST_CASE("a refused write leaves the deck untouched", "[assets][write]")
{
    auto const deck = make_deck();
    temp_dir const sources;
    auto const png = source_file(sources, "art.png");
    auto const svg = source_file(sources, "art.svg");
    auto const bare = source_file(sources, "art");
    auto const gif = source_file(sources, "art.gif");
    auto const fool = ref("major_arcana.00");

    auto const refused = [&](auto const& result, error_code code)
    {
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code == code);
        CHECK(tree_of(deck.path()) == std::vector<std::string>{"deck.toml"});
    };

    SECTION("an image root that is not one")
    {
        for (auto const root : {"h0", "h", "nonsense", "surrogate", "../h1200", "H1200", ""})
        {
            INFO(root);
            refused(write_card_image(deck.path(), root, fool, png), error_code::invalid_argument);
        }
    }

    SECTION("an extension the root does not read")
    {
        refused(write_card_image(deck.path(), "h1200", fool, svg), error_code::invalid_argument);
        refused(write_card_image(deck.path(), "h1200", fool, gif), error_code::invalid_argument);
        refused(write_card_image(deck.path(), "scalable", fool, png), error_code::invalid_argument);
        refused(write_card_image(deck.path(), "ansi32", fool, bare), error_code::invalid_argument);
    }

    SECTION("a reference that is not normal")
    {
        auto const twice = card_reference{.card = card_id::custom_minor("cups", "ace")};
        refused(write_card_image(deck.path(), "h1200", twice, png), error_code::invalid_argument);

        auto const reserved = card_reference{.card = card_id::custom_major("wands")};
        refused(
            write_card_image(deck.path(), "h1200", reserved, png), error_code::invalid_argument
        );

        auto const variant =
            card_reference{.card = card_id::standard_major(6), .variant_key = "Two"};
        refused(write_card_image(deck.path(), "h1200", variant, png), error_code::invalid_argument);
    }

    SECTION("a design key that is not a custom name")
    {
        for (auto const key : {"cups", "Classic", "", "a/b", "../classic"})
        {
            INFO(key);
            refused(
                write_card_back_image(deck.path(), "h1200", key, png), error_code::invalid_argument
            );
        }
    }

    SECTION("a source that is not there")
    {
        refused(
            write_card_image(deck.path(), "h1200", fool, sources.path() / "missing.png"),
            error_code::not_found
        );
        refused(
            write_card_back_image(deck.path(), "h1200", "classic", sources.path() / "missing.png"),
            error_code::not_found
        );
    }
}
