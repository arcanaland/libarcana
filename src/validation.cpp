// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Joins every specification's rules into the one table the lookups read.

#include <arcana/validation.hpp>

#include <deck_rules.hpp>
#include <rule_table.hpp>
#include <spec_pin.hpp>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

namespace arcana
{

namespace validation
{

namespace
{

// Sorted ascending by (spec, code)
constexpr auto catalogue = join_tables(deck_rules);

// needed for std::lower_bound
static_assert(
    std::ranges::is_sorted(catalogue, {}, key_of_rule),
    "the catalogue must be sorted ascending by (spec, code)"
);

static_assert(
    std::ranges::adjacent_find(catalogue, {}, key_of_rule) == catalogue.end(),
    "a specification shouldn't have duplicate codes"
);

// What makes `pin_for`'s precondition hold: no rule cites a version
// spec_pin.hpp carries no text for.
static_assert(
    std::ranges::all_of(
        catalogue,
        [](rule const& r)
        {
            return std::ranges::all_of(
                r.citations(), [](spec_section const& s)
                { return has_pin(s.spec, s.schema_major, s.schema_minor); }
            );
        }
    ),
    "a rule cites a version spec_pin.hpp does not pin"
);

static_assert(
    std::ranges::none_of(
        catalogue,
        [](rule const& r)
        {
            return std::ranges::any_of(
                r.cites,
                [](spec_section const& s)
                {
                    auto const table = rule_table_for(s.spec, s.schema_minor);
                    return table && s.schema_major == table->schema_major &&
                           s.anchor == table->anchor;
                }
            );
        }
    ),
    "cite the rule table by setting in_rules_table"
);

// In the order of rules(spec)
[[nodiscard]] std::span<rule_state const> states_in(specification spec) noexcept
{
    switch (spec)
    {
        case specification::deck:
            return deck_rule_states();
        case specification::esoterica:
        case specification::spread:
            break;
    }

    return {};
}

}  // namespace

}  // namespace validation

std::span<rule const> rules() noexcept
{
    return validation::catalogue;
}

std::span<rule const> rules(specification spec) noexcept
{
    auto const run = std::ranges::equal_range(validation::catalogue, spec, {}, &rule::spec);
    return {run.begin(), run.end()};
}

rule const* find_rule(specification spec, std::string_view code) noexcept
{
    auto const run = rules(spec);
    auto const found = std::ranges::lower_bound(run, code, {}, &rule::code);
    if (found == run.end() || found->code != code)
        return nullptr;

    return &*found;
}

std::optional<rule_state> state_of(specification spec, std::string_view code) noexcept
{
    rule const* const found = find_rule(spec, code);
    if (found == nullptr)
        return std::nullopt;

    return validation::states_in(spec)[static_cast<std::size_t>(found - rules(spec).data())];
}

}  // namespace arcana
