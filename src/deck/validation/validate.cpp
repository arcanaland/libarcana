// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "deck_checks.hpp"
#include "deck_rules.hpp"

#include <check_table.hpp>
#include <context.hpp>
#include <facts.hpp>
#include <finding.hpp>
#include <spec.hpp>
#include <tree.hpp>

#include <arcana/deck.hpp>
#include <arcana/validation.hpp>

#include <toml++/toml.hpp>

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace arcana
{

namespace validation
{

namespace
{

constexpr auto states = states_of(deck_checks);

static_assert(
    checks_match_rules(deck_rules, deck_checks),
    "every deck rule needs a check entry, in the same order"
);

constexpr std::ptrdiff_t known_pending = 71;
static_assert(
    std::ranges::count(states, rule_state::pending) == known_pending,
    "work landed without the checks it required"
);

constexpr std::ptrdiff_t known_deferred = 6;
static_assert(
    std::ranges::count(states, rule_state::deferred) == known_deferred, "six punted checks"
);

constexpr std::ptrdiff_t known_v1_rules = 31;
static_assert(
    std::ranges::count(deck_rules, 1, [](rule const& r) { return r.applies_to.min; }) ==
        known_v1_rules,
    "a rule changed major without the criterion being re-read"
);

}  // namespace

std::span<rule_state const> deck_rule_states() noexcept
{
    return states;
}

}  // namespace validation

std::vector<diagnostic> validate(deck const& d)
{
    auto const major = validation::major_of(d);
    auto const files = validation::walk_deck(d.root_path());

    std::string const source = d.source_toml();
    auto const parsed = toml::parse(source);

    toml::table const empty;
    toml::table const& doc = parsed ? parsed.table() : empty;

    validation::deck_facts const facts(files, doc, major);

    std::vector<diagnostic> found;
    validation::run_checks(
        validation::deck_rules, validation::deck_checks, major,
        [&](validation::check_fn check, rule const& r)
        { check({.d = d, .files = files, .doc = doc, .facts = facts, .r = r, .out = found}); }
    );

    validation::sort_diagnostics(found);
    return found;
}

}  // namespace arcana
