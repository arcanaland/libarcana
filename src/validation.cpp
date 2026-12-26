// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// The public face of deck validation. The catalogue, the harness and the checks
// themselves are in validation/; this file is only the three entry points
// include/validation/arcana/validation.hpp declares.

#include <arcana/validation.hpp>

#include <catalogue.hpp>
#include <context.hpp>
#include <registry.hpp>
#include <spec.hpp>
#include <tree.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace arcana
{

std::span<rule const> rules() noexcept
{
    return validation::all_rules();
}

std::span<rule const> rules(specification spec) noexcept
{
    return validation::rules_of(spec);
}

rule const* find_rule(specification spec, std::string_view code) noexcept
{
    return validation::lookup(spec, code);
}

std::optional<rule_state> state_of(specification spec, std::string_view code) noexcept
{
    return validation::state_of_code(spec, code);
}

std::string_view spec_revision(
    specification spec, std::uint8_t schema_major, std::uint8_t schema_minor
) noexcept
{
    return validation::revision_of(spec, schema_major, schema_minor);
}

std::string spec_url(spec_section section)
{
    return validation::url_of(section);
}

std::span<spec_pin const> spec_pins() noexcept
{
    return validation::all_pins();
}

std::vector<diagnostic> validate(deck const& d)
{
    auto const major = validation::major_of(d);

    auto const files = validation::walk_deck(d.root_path());

    std::vector<diagnostic> found;
    validation::run_all(d, major, files, found);

    // Ascending by (spec, code, card, path, key, message)
    std::ranges::sort(
        found,
        [](diagnostic const& left, diagnostic const& right)
        {
            return std::tie(left.spec, left.code, left.card, left.path, left.key, left.message) <
                   std::tie(
                       right.spec, right.code, right.card, right.path, right.key, right.message
                   );
        }
    );

    return found;
}

}  // namespace arcana
