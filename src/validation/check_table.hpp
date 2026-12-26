// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Pairs a specification's rules with its checks. `Fn` is that specification's
// check function type.

#pragma once

#include <arcana/validation.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace arcana::validation
{

// A check function, or the reason there is none.
template <class Fn>
struct basic_check_body
{
    rule_state state;
    Fn fn = nullptr;

    constexpr basic_check_body(Fn f) : state(rule_state::checked), fn(f) {}
    constexpr explicit basic_check_body(rule_state s) : state(s) {}
};

template <class Fn>
struct basic_check_entry
{
    std::string_view code;
    basic_check_body<Fn> run;
};

// Whether every rule has an entry, in the same order
template <class Fn, std::size_t N>
[[nodiscard]] constexpr bool checks_cover(
    std::array<rule, N> const& rules, std::array<basic_check_entry<Fn>, N> const& checks
)
{
    return std::ranges::equal(rules, checks, {}, &rule::code, &basic_check_entry<Fn>::code);
}

// Each entry's state, in the same order
template <class Fn, std::size_t N>
[[nodiscard]] constexpr std::array<rule_state, N> states_of(
    std::array<basic_check_entry<Fn>, N> const& checks
)
{
    std::array<rule_state, N> states{};
    std::ranges::transform(
        checks, states.begin(), [](basic_check_entry<Fn> const& entry) { return entry.run.state; }
    );
    return states;
}

// Calls `invoke(check, rule)` in table order for each rule that has a check and
// applies to this major.
template <class Fn, std::size_t N, class Invoke>
void run_checks(
    std::array<rule, N> const& rules, std::array<basic_check_entry<Fn>, N> const& checks,
    std::uint8_t major, Invoke invoke
)
{
    for (std::size_t i = 0; i < N; ++i)
    {
        rule const& r = rules[i];

        // TODO
        if (r.needs == phase::library)
            continue;

        if (!r.applies_to.contains(major))
            continue;

        if (checks[i].run.state != rule_state::checked)
            continue;

        invoke(checks[i].run.fn, r);
    }
}

}  // namespace arcana::validation
