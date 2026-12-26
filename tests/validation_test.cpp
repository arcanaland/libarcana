// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// The catalogue's invariants.

#include <arcana/deck.hpp>
#include <arcana/validation.hpp>

#include "support/empty_deck.hpp"
#include "validation/fixture.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace arcana;

using arcana_test::codes_of;
using arcana_test::validate_fixture;
using arcana_test::validation_fixtures;

namespace
{

// [a-z][a-z0-9]*(-[a-z0-9]+)*
bool is_flat_kebab_case(std::string_view text)
{
    if (text.empty() || text.front() < 'a' || text.front() > 'z')
        return false;

    if (text.back() == '-')
        return false;

    bool previous_was_hyphen = false;
    for (char const c : text)
    {
        bool const is_lower = c >= 'a' && c <= 'z';
        bool const is_digit = c >= '0' && c <= '9';
        bool const is_hyphen = c == '-';

        if (!is_lower && !is_digit && !is_hyphen)
            return false;
        if (is_hyphen && previous_was_hyphen)
            return false;

        previous_was_hyphen = is_hyphen;
    }

    return true;
}

std::size_t sentence_count(std::string_view text)
{
    std::size_t count = text.ends_with('.') ? 1 : 0;
    for (std::size_t at = text.find(". "); at != std::string_view::npos;
         at = text.find(". ", at + 1))
        ++count;

    return count;
}

std::size_t word_count(std::string_view text)
{
    return static_cast<std::size_t>(std::ranges::count(text, ' ')) + 1;
}

}  // namespace

TEST_CASE("severity and phase are ordered as declared", "[validation]")
{
    STATIC_REQUIRE(severity::pedantic < severity::info);
    STATIC_REQUIRE(severity::info < severity::warning);
    STATIC_REQUIRE(severity::warning < severity::error);

    STATIC_REQUIRE(phase::document < phase::filesystem);
    STATIC_REQUIRE(phase::filesystem < phase::library);
}

TEST_CASE("schema_range::contains covers its closed interval", "[validation]")
{
    constexpr schema_range two_only{2, 2};
    STATIC_REQUIRE_FALSE(two_only.contains(1));
    STATIC_REQUIRE(two_only.contains(2));
    STATIC_REQUIRE_FALSE(two_only.contains(3));

    constexpr schema_range both{1, 2};
    STATIC_REQUIRE(both.contains(1));
    STATIC_REQUIRE(both.contains(2));
    STATIC_REQUIRE_FALSE(both.contains(0));
}

TEST_CASE("the catalogue is not empty", "[validation]")
{
    CHECK_FALSE(rules().empty());
}

TEST_CASE("the catalogue is sorted strictly ascending by code", "[validation]")
{
    auto const all = rules();
    for (std::size_t i = 1; i < all.size(); ++i)
        REQUIRE(all[i - 1].code < all[i].code);
}

TEST_CASE("find_rule is a bijection over the catalogue", "[validation]")
{
    for (auto const& r : rules())
    {
        auto const* found = find_rule(specification::deck, r.code);
        REQUIRE(found != nullptr);
        CHECK(found == &r);
    }
}

TEST_CASE("find_rule rejects a code the catalogue does not carry", "[validation]")
{
    CHECK(find_rule(specification::deck, "no-such-rule-exists") == nullptr);
    CHECK(find_rule(specification::deck, "") == nullptr);
}

TEST_CASE("every rule has an implementation state", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(state_of(specification::deck, r.code).has_value());
    }
}

TEST_CASE("state_of rejects a code the catalogue does not carry", "[validation]")
{
    CHECK_FALSE(state_of(specification::deck, "no-such-rule-exists").has_value());
    CHECK_FALSE(state_of(specification::deck, "").has_value());
}

TEST_CASE("every rule belongs to the deck specification", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(r.spec == specification::deck);
        CHECK(r.since_minor == 0);
    }
}

TEST_CASE("rules of one specification are its run of the catalogue", "[validation]")
{
    auto const all = rules();
    auto const deck_rules = rules(specification::deck);

    CHECK(deck_rules.data() == all.data());
    CHECK(deck_rules.size() == all.size());

    CHECK(rules(specification::esoterica).empty());
    CHECK(rules(specification::spread).empty());
}

TEST_CASE("a deck code names no rule of another specification", "[validation]")
{
    auto const code = rules(specification::deck).front().code;

    for (auto const spec : {specification::esoterica, specification::spread})
    {
        CHECK(find_rule(spec, code) == nullptr);
        CHECK_FALSE(state_of(spec, code).has_value());
    }
}

TEST_CASE("a rule in a rule table has a table to cite", "[validation]")
{
    for (auto const& r : rules())
    {
        if (!r.in_rules_table)
            continue;

        INFO("rule: " << r.code);
        CHECK(rule_table_for(r.spec).has_value());
    }
}

TEST_CASE("rule_table_for names each specification's table", "[validation]")
{
    constexpr auto deck_table = rule_table_for(specification::deck);
    STATIC_REQUIRE(deck_table.has_value());
    STATIC_REQUIRE(deck_table->schema_major == rule_table_section.schema_major);
    STATIC_REQUIRE(deck_table->anchor == rule_table_section.anchor);
    STATIC_REQUIRE(deck_table->spec == specification::deck);
    STATIC_REQUIRE(deck_table->schema_minor == 0);

    STATIC_REQUIRE(rule_table_for(specification::deck, 1)->schema_minor == 1);

    for (auto const spec : {specification::esoterica, specification::spread})
    {
        auto const table = rule_table_for(spec, 1);
        REQUIRE(table.has_value());
        CHECK(table->schema_major == 1);
        CHECK(table->schema_minor == 1);
        CHECK(table->anchor == "114-validation-rules");
        CHECK(table->spec == spec);
    }
}

TEST_CASE("a rule cites the table of the minor that added it", "[validation]")
{
    rule later = *find_rule(specification::deck, "bad-cards-table-key");
    later.since_minor = 1;

    auto const cited = later.citations();
    REQUIRE(cited.size() == later.cites.size() + 1);
    CHECK(cited.entries[cited.size() - 1].anchor == rule_table_section.anchor);
    CHECK(cited.entries[cited.size() - 1].schema_minor == 1);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
TEST_CASE("the deprecated lookups forward to the deck specification", "[validation]")
{
    auto const code = rules().front().code;

    CHECK(find_rule(code) == find_rule(specification::deck, code));
    CHECK(state_of(code) == state_of(specification::deck, code));
    CHECK(spec_revision(2) == spec_revision(specification::deck, 2));
    CHECK_FALSE(spec_revision(2).empty());
}
#pragma GCC diagnostic pop

TEST_CASE("every rule is fully populated", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK_FALSE(r.code.empty());
        CHECK_FALSE(r.area.empty());
        CHECK_FALSE(r.cites.empty());
        CHECK_FALSE(r.explanation.empty());
    }
}

TEST_CASE("every code is flat kebab-case", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(is_flat_kebab_case(r.code));
    }
}

TEST_CASE("every area is one of the nine", "[validation]")
{
    constexpr std::array<std::string_view, 9> areas{
        "deck", "ids", "images", "backs", "cards", "names", "ansi", "surrogate", "container"
    };

    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(std::ranges::find(areas, r.area) != areas.end());
    }
}

TEST_CASE("no explanation interpolates", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(r.explanation.find('{') == std::string_view::npos);
        CHECK(r.explanation.find('}') == std::string_view::npos);
        CHECK(r.explanation.find('%') == std::string_view::npos);
    }
}

TEST_CASE("every explanation is a sentence or two and no more", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(r.explanation.ends_with('.'));
        CHECK(sentence_count(r.explanation) >= 1);
        CHECK(sentence_count(r.explanation) <= 3);
        CHECK(word_count(r.explanation) <= 40);
    }
}

TEST_CASE("every schema range names a major this specification has", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK(r.applies_to.min >= 1);
        CHECK(r.applies_to.min <= r.applies_to.max);
        CHECK(r.applies_to.max <= 2);
    }
}

TEST_CASE("no rule listed in DECK.md#104-validation-rules sits below the floor", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);

        if (r.in_rules_table)
            CHECK(r.default_level >= severity::warning);
    }
}

TEST_CASE("no rule ships experimental", "[validation]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);
        CHECK_FALSE(r.experimental);
    }
}


TEST_CASE("every rule beyond a single deck is named", "[validation]")
{
    constexpr std::array<std::string_view, 5> beyond_one_deck{
        "bad-container-entry-type", "bad-container-layout", "duplicate-deck-identifier",
        "missing-container-mimetype", "unsafe-container-entry-name"
    };

    std::vector<std::string_view> library_wide;
    for (auto const& r : rules())
        if (r.needs == phase::library)
            library_wide.push_back(r.code);

    std::ranges::sort(library_wide);
    CHECK(std::ranges::equal(library_wide, beyond_one_deck));
}

TEST_CASE("schema_major", "[validation]")
{
    auto const major_of = [](std::string_view text)
    {
        deck_metadata metadata;
        metadata.schema_version = text;
        return schema_major(metadata);
    };

    CHECK(major_of("2.0") == 2);
    CHECK(major_of("1.0") == 1);
    CHECK(major_of("10.3") == 10);

    CHECK_FALSE(major_of("").has_value());
    CHECK_FALSE(major_of("2").has_value());
    CHECK_FALSE(major_of("2.0.1").has_value());
}

TEST_CASE("schema_major rejects a major it cannot carry", "[validation]")
{
    deck_metadata metadata;
    metadata.schema_version = "256.0";
    CHECK_FALSE(schema_major(metadata).has_value());
}

// ---------------------------------------------------------------------------
// Coverage
// ---------------------------------------------------------------------------

namespace
{

// TODO: need to figure out what to do with these
constexpr std::array<std::string_view, 6> deferred{
    // Needs an image decoder
    "aspect-ratio-mismatch",

    // The only phase::library rule
    "duplicate-deck-identifier",

    // can't be reached via current API of validate(deck const&)
    "bad-container-entry-type",
    "bad-container-layout",
    "missing-container-mimetype",
    "unsafe-container-entry-name",
};

// This should be zero when we're done
constexpr std::array<std::string_view, 71> not_yet_covered{
    "artwork-rating-exceeds-deck",
    "backslash-in-path",
    "bad-card-size-mm",
    "bad-content-rating-key",
    "bad-gtin",
    "bad-isbn",
    "bad-language-tag",
    "bad-link-rel",
    "bad-link-url",
    "bad-name-template-placeholder",
    "bad-oars-descriptor",
    "bad-palette-color",
    "bad-palette-weight",
    "bad-pips-value",
    "bad-product-id-key",
    "bad-published-date",
    "bad-rights-field-value",
    "bad-rights-status-uri",
    "bad-schema-version",
    "bad-spdx-expression",
    "bom-in-toml",
    "card-size-aspect-mismatch",
    "creator-equals-artist",
    "deck-has-no-cards",
    "deck-rating-exceeds-artwork",
    "deprecated-1-0-key",
    "expands-with-excluded-cards",
    "language-tag-case-collision",
    "malformed-deck-toml",
    "malformed-name-file",
    "malformed-surrogate-file",
    "missing-alt-text",
    "missing-artwork-complete",
    "missing-deck-toml",
    "missing-default-language-file",
    "missing-license-file",
    "missing-license-text",
    "missing-packager",
    "name-table-from-later-version",
    "no-rights-statement",
    "non-canonical-language-tag",
    "non-utf8-name-file",
    "non-utf8-toml",
    "packager-equals-artist",
    "palette-weights-length-mismatch",
    "palette-weights-sum-too-large",
    "partial-alt-text-in-facet",
    "redistribution-contradicts-rights-status",
    "redistribution-narrower-than-license",
    "skipped-name-template",
    "surrogate-deck-redistribution-full",
    "surrogate-deck-unlinked",
    "surrogate-deck-without-buy-link",
    "surrogate-deck-without-license",
    "symlink-escapes-deck-root",
    "unknown-artwork-rating-system",
    "unknown-metadata-alt-text-key",
    "unknown-name-entity-kind",
    "unknown-name-facet",
    "unknown-name-key",
    "unknown-surrogate-key",
    "unknown-table",
    "unlocalized-fallback-string",
    "unnamed-extended-major",
    "unregistered-content-rating-system",
    "unregistered-link-rel",
    "unregistered-product-id-scheme",
    "unregistered-related-rel",
    "unsafe-path",
    "unused-artwork-complete",
    "wrong-value-type",
};

bool contains(std::span<std::string_view const> haystack, std::string_view needle)
{
    return std::ranges::find(haystack, needle) != haystack.end();
}

}  // namespace

TEST_CASE("the three coverage lists partition the catalogue", "[validation][coverage]")
{
    std::vector<std::string_view> covered;
    for (auto const& name : validation_fixtures)
        for (auto const code : codes_of(validate_fixture(name)))
            if (!contains(covered, code))
                covered.push_back(code);

    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);

        int const memberships = static_cast<int>(contains(covered, r.code)) +
                                static_cast<int>(contains(not_yet_covered, r.code)) +
                                static_cast<int>(contains(deferred, r.code));

        CHECK(memberships == 1);
    }

    for (auto const code : covered)
    {
        INFO("code: " << code);
        CHECK(find_rule(specification::deck, code) != nullptr);
    }

    CHECK(covered.size() + not_yet_covered.size() + deferred.size() == rules().size());
}

TEST_CASE("state_of agrees with the coverage lists", "[validation][coverage]")
{
    for (auto const& r : rules())
    {
        INFO("rule: " << r.code);

        auto const state = state_of(specification::deck, r.code);
        REQUIRE(state.has_value());

        if (contains(deferred, r.code))
            CHECK(*state == rule_state::deferred);
        else if (contains(not_yet_covered, r.code))
            CHECK(*state == rule_state::pending);
        else
            CHECK(*state == rule_state::checked);
    }
}

TEST_CASE("every code a fixture fires is a checked rule", "[validation][coverage]")
{
    for (auto const& name : validation_fixtures)
        for (auto const code : codes_of(validate_fixture(name)))
        {
            INFO("fixture: " << name << ", code: " << code);
            CHECK(state_of(specification::deck, code) == rule_state::checked);
        }
}

TEST_CASE("no deferred rule has a fixture that fires it", "[validation][coverage]")
{
    for (auto const& name : validation_fixtures)
        for (auto const code : codes_of(validate_fixture(name)))
        {
            INFO("fixture: " << name);
            CHECK_FALSE(contains(deferred, code));
        }
}

// ---------------------------------------------------------------------------
// Harness
// ---------------------------------------------------------------------------

TEST_CASE("validate on a deck with no root on disk reads nothing from a tree", "[validation]")
{
    deck const empty = arcana::testing::empty_deck();

    for (auto const& one : validate(empty))
    {
        INFO("code: " << one.code);

        rule const* r = find_rule(one.spec, one.code);
        REQUIRE(r != nullptr);

        CHECK(r->needs == phase::document);
        CHECK_FALSE(one.path.has_value());
    }
}

TEST_CASE("validate reports only deck findings", "[validation]")
{
    for (auto const& name : validation_fixtures)
        for (auto const& one : validate_fixture(name))
        {
            INFO("fixture: " << name << ", code: " << one.code);
            CHECK(one.spec == specification::deck);
        }
}

TEST_CASE("validate is deterministic", "[validation]")
{
    auto const once = codes_of(validate_fixture(validation_fixtures.front()));
    auto const twice = codes_of(validate_fixture(validation_fixtures.front()));
    CHECK(once == twice);
}

TEST_CASE("validate never runs a rule that needs a whole library", "[validation]")
{
    for (auto const& name : validation_fixtures)
        for (auto const code : codes_of(validate_fixture(name)))
        {
            INFO("code: " << code);
            REQUIRE(find_rule(specification::deck, code) != nullptr);
            CHECK(find_rule(specification::deck, code)->needs != phase::library);
        }
}
