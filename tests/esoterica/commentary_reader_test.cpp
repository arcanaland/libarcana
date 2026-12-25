// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "temp_dir.hpp"

#include <commentary_reader.hpp>

#include <arcana/card.hpp>
#include <arcana/error.hpp>
#include <arcana/esoterica/commentary.hpp>
#include <arcana/esoterica/loader.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

using namespace arcana::esoterica;

using arcana::card_id;
using arcana::error_code;
using arcana::sharing_terms;
using arcana::esoterica::detail::read_commentary;
using arcana::esoterica::detail::read_failure;
using arcana_test::temp_dir;

namespace
{

using strings = std::vector<std::string>;

// Loads a commentary of `body` beneath a [meta] the caller may add keys to
commentary load_text(std::string_view body, std::string_view meta = "")
{
    temp_dir const dir;
    dir.write("book.toml", std::format("[meta]\nschema_version = \"1.0\"\n{}\n{}", meta, body));

    auto loaded = load_commentary(dir.path() / "book.toml");
    if (!loaded)
        FAIL(loaded.error().message);

    return *loaded;
}

commentary_metadata metadata_of(std::string_view meta)
{
    return load_text("", meta).metadata();
}

entry_content fool_of(std::string_view body)
{
    auto const fool = load_text(body).find_card(card_id::standard_major(0));
    REQUIRE(fool);
    return fool->content;
}

template <typename T>
strings keys_of(std::vector<T> const& items)
{
    strings keys;
    for (auto const& one : items)
        keys.push_back(one.key);

    return keys;
}

}  // namespace

// ----- Document order -------------

TEST_CASE("targets, slots and leaves keep document order", "[esoterica]")
{
    auto const book = load_text(R"(
[group.suits.wands.passages]
text = "1"
[group.all.passages]
text = "2"
[group.suits.cups.passages]
text = "3"
[group."org.example/spread/three#past".passages]
text = "4"
[group.arcana.minor.passages]
text = "5"

[card."major_arcana.21".x_zebra]
[card."major_arcana.21".x_apple]

[card."major_arcana.00".passages]
zebra = "1"
nested.zulu = "2"
middle = "3"
nested.alpha = "4"
[card."major_arcana.00".passages.deep]
yankee = "5"
bravo = "6"
[card."major_arcana.00".correspondences]
zodiac = "1"
x_b.y = "2"
element = "3"
x_b.a = "4"
[card."major_arcana.00".symbols.zebra]
text = "1"
[card."major_arcana.00".symbols.apple]
text = "2"
[card."major_arcana.00".artwork.zebra]
text = "1"
[card."major_arcana.00".artwork.apple]
text = "2"
)");

    strings groups;
    for (auto const& group : book.groups())
        groups.push_back(group.id.to_key());
    CHECK(
        groups ==
        strings{"suits.wands", "all", "suits.cups", "org.example/spread/three#past", "arcana.minor"}
    );

    REQUIRE(book.cards().size() == 2);
    CHECK(book.cards()[0].id == card_id::standard_major(21));
    CHECK(book.cards()[0].content.undefined_slots == strings{"x_zebra", "x_apple"});

    auto const& fool = book.cards()[1].content;
    CHECK(
        keys_of(fool.passages) ==
        strings{"zebra", "nested.zulu", "middle", "nested.alpha", "deep.yankee", "deep.bravo"}
    );
    CHECK(keys_of(fool.correspondences) == strings{"zodiac", "x_b.y", "element", "x_b.a"});
    CHECK(keys_of(fool.symbols) == strings{"zebra", "apple"});
    CHECK(keys_of(fool.artwork) == strings{"zebra", "apple"});
}

TEST_CASE("keys on one line keep their order", "[esoterica]")
{
    auto const fool = fool_of(R"(
[card."major_arcana.00"]
passages = { zebra = "1", apple = "2", nested = { yankee = "3", bravo = "4" } }
)");

    CHECK(keys_of(fool.passages) == strings{"zebra", "apple", "nested.yankee", "nested.bravo"});
}

// ----- [meta] -------------

TEST_CASE("missing required keys still load", "[esoterica]")
{
    auto const metadata = metadata_of("");

    CHECK_FALSE(metadata.identifier);
    CHECK(metadata.name.empty());
    CHECK_FALSE(metadata.license);
}

TEST_CASE("malformed strings are kept as written", "[esoterica]")
{
    auto const metadata = metadata_of(R"(
identifier = "Not An Identifier"
license = "Nonsense OR"
default_language = "not_a_tag"
)");

    CHECK(metadata.identifier == "Not An Identifier");
    CHECK(metadata.license == "Nonsense OR");
    CHECK(metadata.effective_language() == "not_a_tag");
}

TEST_CASE("an unregistered token is other, with its name", "[esoterica]")
{
    auto const metadata = metadata_of(R"(
type = "x_lecture"
relation = "x_responds_to"
work = { type = "facet.love" }
)");

    CHECK(metadata.type == commentary_type::other);
    CHECK(metadata.type_name == "x_lecture");
    CHECK(metadata.relation == work_relation::other);
    CHECK(metadata.relation_name == "x_responds_to");
    REQUIRE(metadata.work);
    CHECK(metadata.work->type == commentary_type::other);
    CHECK(metadata.work->type_name == "facet.love");
}

TEST_CASE("unrecognized sharing terms grant nothing", "[esoterica]")
{
    auto const metadata = metadata_of("redistribution = \"surrogate\"\nderivation = true");

    CHECK(metadata.redistribution == sharing_terms::unstated);
    CHECK(metadata.derivation == sharing_terms::unstated);
}

TEST_CASE("a related row without a string rel and target is skipped", "[esoterica]")
{
    auto const related = metadata_of(R"(
related = [
  "pattern",
  { rel = "about" },
  { target = "org.example/deck/example-tarot" },
  { rel = 1, target = "org.example/deck/example-tarot" },
  { rel = "pattern", target = "land.arcana/pattern/rider-waite-smith", key = "odd" },
]
)")
                             .related;

    REQUIRE(related.size() == 1);
    CHECK(related[0].rel == commentary_rel::pattern);
    CHECK(related[0].key == "odd");
}

TEST_CASE("work keys directly under [meta] are not the work's", "[esoterica]")
{
    auto const metadata = metadata_of(R"(
id = "invalid-book"
publisher = "Fool Oops"
published_date = "2019"
isbn = "0"
url = "https://oops.invalid"
rights_status = "https://oops.invalid"
)");

    CHECK_FALSE(metadata.work);
    CHECK_FALSE(metadata.identifier);

    auto const with_work = metadata_of("publisher = \"Fool Oops\"\nwork = {}");
    REQUIRE(with_work.work);
    CHECK(*with_work.work == commentary_work{});
}

// ----- Passages -------------

TEST_CASE("a passage key with a part that is no custom name is skipped", "[esoterica]")
{
    auto const fool = fool_of(R"(
[card."major_arcana.00".passages]
"advice.work" = "one key with a dot in it"
Upper = "case"
9lives = "digit"
"Bad Step".text = "beneath a bad step"
king = "a rank is an ordinary key here"
kept = "yes"
)");

    CHECK(keys_of(fool.passages) == strings{"king", "kept"});
}

TEST_CASE("reserved passages are skipped", "[esoterica]")
{
    CHECK(fool_of(R"(
[card."major_arcana.00".passages]
upright = "u"
reversed = "r"
symbols.dog = "s"
)")
              .passages.empty());

    auto const fool = fool_of(R"(
[card."major_arcana.00".passages]
reversed.reversed.text = "twice"
reversed.text = "once"
)");
    CHECK(keys_of(fool.passages) == strings{"reversed.text"});
}

TEST_CASE("an ill-typed or empty passage is skipped whole", "[esoterica]")
{
    auto const fool = fool_of(R"(
[card."major_arcana.00".passages]
empty = ""
none = []
number = 3
mixed = ["one", 2]
hollow = ["one", ""]
tables = [{ text = "x" }]
date = 2026-01-01
kept = ["one", "two"]
)");

    REQUIRE(keys_of(fool.passages) == strings{"kept"});
    CHECK(fool.passages[0].value == text_value{strings{"one", "two"}});
}

// ----- Symbols and artwork notes -------------

TEST_CASE("a symbol or artwork note needs a usable text", "[esoterica]")
{
    auto const slot = GENERATE("symbols", "artwork");
    CAPTURE(slot);

    auto const fool = fool_of(
        std::format(
            R"(
[card."major_arcana.00".{}]
bare = "not a table"
no_text = {{ label = "Label" }}
empty = {{ text = "" }}
mixed = {{ text = ["one", 2] }}
"Bad Key" = {{ text = "x" }}
dotted.key = {{ text = "a field, not a note" }}
kept = {{ text = "yes", label = 3, artwork = "", x_field = "ignored" }}
)",
            slot
        )
    );

    if (std::string_view{slot} == "symbols")
    {
        REQUIRE(keys_of(fool.symbols) == strings{"kept"});
        CHECK_FALSE(fool.symbols[0].label);
        CHECK_FALSE(fool.symbols[0].artwork);
    }
    else
    {
        REQUIRE(keys_of(fool.artwork) == strings{"kept"});
        CHECK_FALSE(fool.artwork[0].label);
    }
}

// ----- Correspondences -------------

TEST_CASE("a correspondence is a scalar or a non-empty array of them", "[esoterica]")
{
    auto const fool = fool_of(R"(
[card."major_arcana.00".correspondences]
date = 2026-01-01
time = 07:32:00
none = []
nested = [[1]]
dated = [1, 2026-01-01]
"a.b" = 1
integer = 1
real = 1.0
truth = true
)");

    REQUIRE(keys_of(fool.correspondences) == strings{"integer", "real", "truth"});
    CHECK(fool.correspondences[0].value == correspondence_value{scalar{std::int64_t{1}}});
    CHECK(fool.correspondences[1].value == correspondence_value{scalar{1.0}});
    CHECK(fool.correspondences[2].value == correspondence_value{scalar{true}});
}

// ----- Slots and targets -------------

TEST_CASE("a slot of the wrong type is empty", "[esoterica]")
{
    auto const fool = fool_of(R"(
[card."major_arcana.00"]
passages = "text"
symbols = 3
cards = ["major_arcana.01"]
"Not A Slot" = {}
x_video = "anything"
)");

    CHECK(fool == entry_content{.undefined_slots = {"x_video"}});
}

TEST_CASE("ill-formed card targets are skipped and empty ones kept", "[esoterica]")
{
    auto const book = load_text(R"(
[card."major_arcana.06:two_women".passages]
text = "a variant"
[card.major_arcana.00.passages]
text = "unquoted"
[card."major_arcana.21"]
[card]
"major_arcana.20" = "not a table"
)");

    REQUIRE(book.cards().size() == 1);
    CHECK(book.cards()[0].id == card_id::standard_major(21));
    CHECK(book.cards()[0].content == entry_content{});
}

TEST_CASE("ill-formed groups are skipped", "[esoterica]")
{
    auto const book = load_text(R"(
[group.arcana.middle.passages]
text = "x"
[group.classes.trump.passages]
text = "x"
[group.custom."Bad Name".passages]
text = "x"
[group.spreads.three.passages]
text = "x"
[group."Not/An Identifier".passages]
text = "x"
[group."org.example"]
[group.custom.kept]
cards = ["major_arcana.18", "major_arcana.18:variant", "nonsense", 3]
[group.suits.cups]
cards = ["major_arcana.18"]
)");

    REQUIRE(book.groups().size() == 2);
    CHECK(book.groups()[0].id.to_key() == "custom.kept");
    CHECK(book.groups()[0].cards == std::vector{card_id::standard_major(18)});
    CHECK(book.groups()[1].id.to_key() == "suits.cups");
    CHECK(book.groups()[1].cards.empty());
    CHECK(book.groups()[1].content == entry_content{});
}

TEST_CASE("unknown top-level tables are not an error", "[esoterica]")
{
    CHECK(load_text("[app.\"org.example\"]\nx = 1\n[passages]\ntext = \"x\"").cards().empty());
}

// ----- Failures -------------

TEST_CASE("each failure has a public code and an internal reason", "[esoterica]")
{
    struct failing
    {
        std::string_view text;
        read_failure reason;
        error_code code;
    };

    auto const [text, reason, code] = GENERATE(
        failing{"not [valid toml", read_failure::not_toml, error_code::parse_error},
        failing{"", read_failure::not_a_commentary, error_code::parse_error},
        failing{"meta = 3", read_failure::not_a_commentary, error_code::parse_error},
        failing{
            "[meta]\nname = \"Invalid Book\"", read_failure::not_a_commentary,
            error_code::parse_error
        },
        failing{
            "[meta]\nschema_version = 1.0", read_failure::malformed_version, error_code::parse_error
        },
        failing{
            "[meta]\nschema_version = \"1\"", read_failure::malformed_version,
            error_code::parse_error
        },
        failing{
            "[meta]\nschema_version = \"0.1\"", read_failure::unsupported_major,
            error_code::unsupported_version
        },
        failing{
            "[meta]\nschema_version = \"2.0\"", read_failure::unsupported_major,
            error_code::unsupported_version
        }
    );
    CAPTURE(text);

    temp_dir const dir;
    dir.write("invalid-book.toml", text);
    auto const file = dir.path() / "invalid-book.toml";

    auto const read = read_commentary(file);
    REQUIRE_FALSE(read);
    CHECK(read.error().reason == reason);

    auto const loaded = load_commentary(file);
    REQUIRE_FALSE(loaded);
    CHECK(loaded.error().code == code);
    CHECK(loaded.error().message.contains("invalid-book.toml"));
}

TEST_CASE("a file that cannot be read is unreadable", "[esoterica]")
{
    temp_dir const dir;

    auto const missing = read_commentary(dir.path() / "missing.toml");
    REQUIRE_FALSE(missing);
    CHECK(missing.error().reason == read_failure::unreadable);
    CHECK(missing.error().problem.code == error_code::not_found);

    auto const directory = read_commentary(dir.path());
    REQUIRE_FALSE(directory);
    CHECK(directory.error().reason == read_failure::unreadable);
    CHECK(directory.error().problem.code == error_code::parse_error);
}

TEST_CASE("a later minor version loads", "[esoterica]")
{
    temp_dir const dir;
    dir.write("book.toml", "[meta]\nschema_version = \"1.7\"\n");

    CHECK(load_commentary(dir.path() / "book.toml"));
}
