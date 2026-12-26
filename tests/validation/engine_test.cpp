// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <check_table.hpp>
#include <finding.hpp>
#include <rule_table.hpp>

#include <arcana/validation.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>

using arcana::diagnostic;
using arcana::phase;
using arcana::rule;
using arcana::rule_state;
using arcana::schema_range;
using arcana::severity;
using arcana::specification;

using namespace arcana::validation;

namespace
{

constexpr rule made_up(
    std::string_view code, specification spec, phase needs = phase::document,
    schema_range applies_to = {.min = 1, .max = 1}
)
{
    return {
        .code = code,
        .default_level = severity::warning,
        .area = "test",
        .needs = needs,
        .cites = {},
        .in_rules_table = false,
        .explanation = "",
        .applies_to = applies_to,
        .experimental = false,
        .spec = spec,
    };
}

constexpr std::array deck_table{
    made_up("bad-name", specification::deck),
    made_up("too-old", specification::deck),
};

constexpr std::array esoterica_table{
    made_up("bad-name", specification::esoterica),
    made_up("deferred", specification::esoterica),
    made_up("later-major", specification::esoterica, phase::document, {.min = 2, .max = 2}),
    made_up("needs-library", specification::esoterica, phase::library),
    made_up("pending", specification::esoterica),
    made_up("wrong-key", specification::esoterica),
};

// A context with no deck in it
struct context
{
    rule const& r;
    std::vector<diagnostic>& out;
};

using context_fn = void (*)(context const&);
using entry = basic_check_entry<context_fn>;
using body = basic_check_body<context_fn>;

void report(context const& ctx)
{
    ctx.out.push_back(diagnostic_of(ctx.r, {.message = "found", .key = "a.b"}));
}

constexpr std::array esoterica_checks{
    entry{.code = "bad-name", .run = report},
    entry{.code = "deferred", .run = body{rule_state::deferred}},
    entry{.code = "later-major", .run = report},
    entry{.code = "needs-library", .run = report},
    entry{.code = "pending", .run = body{rule_state::pending}},
    entry{.code = "wrong-key", .run = report},
};

}  // namespace

TEST_CASE("joined tables are ordered by specification, then code", "[validation][engine]")
{
    constexpr auto joined = join_tables(deck_table, esoterica_table);

    STATIC_REQUIRE(joined.size() == deck_table.size() + esoterica_table.size());
    STATIC_REQUIRE(std::ranges::is_sorted(joined, {}, key_of_rule));

    // One code, two specifications
    STATIC_REQUIRE(joined[0].code == joined[deck_table.size()].code);
    STATIC_REQUIRE(joined[0].spec == specification::deck);
    STATIC_REQUIRE(joined[deck_table.size()].spec == specification::esoterica);
}

TEST_CASE("a check table must list its rules in order", "[validation][engine]")
{
    STATIC_REQUIRE(checks_match_rules(esoterica_table, esoterica_checks));

    auto swapped = esoterica_checks;
    std::ranges::swap(swapped.front(), swapped.back());
    CHECK_FALSE(checks_match_rules(esoterica_table, swapped));
}

TEST_CASE("only rules that have a check and apply are run", "[validation][engine]")
{
    std::vector<diagnostic> found;
    run_checks(
        esoterica_table, esoterica_checks, 1,
        [&found](context_fn check, rule const& r) { check({.r = r, .out = found}); }
    );

    REQUIRE(found.size() == 2);
    CHECK(found[0].code == "bad-name");
    CHECK(found[1].code == "wrong-key");

    for (auto const& one : found)
    {
        CHECK(one.spec == specification::esoterica);
        CHECK(one.level == severity::warning);
        CHECK(one.message == "found");
        CHECK(one.key == "a.b");
    }
}

TEST_CASE("diagnostics sort by specification before code", "[validation][engine]")
{
    std::vector<diagnostic> found{
        diagnostic_of(esoterica_table.front(), {.message = "third"}),
        diagnostic_of(deck_table.back(), {.message = "second"}),
        diagnostic_of(deck_table.front(), {.message = "first"}),
    };

    sort_diagnostics(found);

    CHECK(found[0].message == "first");
    CHECK(found[1].message == "second");
    CHECK(found[2].message == "third");
}
