// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/deck.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace arcana
{

// Which Arcana Land specification something refers to.
enum class specification : std::uint8_t
{
    deck,
    esoterica,
    spread,
};

// How much a validation finding matters.
enum class severity : std::uint8_t
{
    pedantic,
    info,
    warning,
    error,
};

// What a validation check needs before it can run.
enum class phase : std::uint8_t
{
    // The parsed TOML suffices.
    document,

    // The check must read the deck's tree.
    filesystem,

    // The check needs sibling decks
    library,
};

// A range of schema_version majors of one specification.
struct schema_range
{
    std::uint8_t min;
    std::uint8_t max;

    [[nodiscard]] constexpr bool contains(std::uint8_t major) const noexcept
    {
        return major >= min && major <= max;
    }
};

struct spec_section
{
    std::uint8_t schema_major;

    // slug of section heading without the leading #
    std::string_view anchor;

    specification spec = specification::deck;
    std::uint8_t schema_minor = 0;
};

// The deck specification's rule table
inline constexpr spec_section rule_table_section{
    .schema_major = 2, .anchor = "104-validation-rules"
};

// The rule table of one specification for a given minor
[[nodiscard]] constexpr std::optional<spec_section> rule_table_for(
    specification spec, std::uint8_t minor = 0
) noexcept
{
    switch (spec)
    {
        case specification::deck:
        {
            spec_section table = rule_table_section;
            table.schema_minor = minor;
            return table;
        }
        case specification::esoterica:
        case specification::spread:
            return spec_section{
                .schema_major = 1,
                .anchor = "114-validation-rules",
                .spec = spec,
                .schema_minor = minor,
            };
    }

    return std::nullopt;
}

struct spec_citations
{
    static constexpr std::size_t capacity = 5;
    std::array<spec_section, capacity> entries;

    std::uint8_t count;

    constexpr spec_citations() noexcept : entries{}, count{0} {}

    template <std::same_as<spec_section>... Sections>
        requires(sizeof...(Sections) >= 1)
    constexpr spec_citations(Sections... sections) noexcept
        : entries{sections...}, count{static_cast<std::uint8_t>(sizeof...(sections))}
    {
        static_assert(sizeof...(sections) < capacity);
    }

    [[nodiscard]] constexpr spec_section const* begin() const noexcept
    {
        return entries.data();
    }

    [[nodiscard]] constexpr spec_section const* end() const noexcept
    {
        return entries.data() + count;
    }

    [[nodiscard]] constexpr std::size_t size() const noexcept
    {
        return count;
    }

    [[nodiscard]] constexpr bool empty() const noexcept
    {
        return count == 0;
    }
};

// One entry of the diagnostic catalogue.
struct rule
{
    // Flat kebab-case, e.g. "orphan-image".
    std::string_view code;

    // The severity a consumer gets
    severity default_level;

    // The part of its specification this rule is about, e.g. "cards".
    std::string_view area;

    // document/filesystem/library
    phase needs;

    // Where the spec states this rule
    spec_citations cites;

    // Whether the rule table of this rule's specification lists it.
    bool in_rules_table;

    // Static non-interpolated explanation of rule
    std::string_view explanation;

    // The majors of its specification this rule is judged against.
    schema_range applies_to;

    // A new check (excluded from the default set)
    bool experimental;

    // Codes are unique only within one specification.
    specification spec = specification::deck;

    // The minor of `applies_to.min` that added this rule. It does not limit
    // which declared versions the rule judges.
    std::uint8_t since_minor = 0;

    // Every section this rule cites
    [[nodiscard]] constexpr spec_citations citations() const noexcept
    {
        if (!in_rules_table)
            return cites;

        spec_citations all = cites;
        if (auto const table = rule_table_for(spec, since_minor))
            all.entries[all.count++] = *table;

        return all;
    }
};

// Whether a rule is actually implemented
enum class rule_state : std::uint8_t
{
    // A check runs for this rule.
    checked,

    // Catalogued, no check written yet.
    pending,

    // Deliberately not implemented
    deferred,
};

// Every specification's rules, sorted ascending by (spec, code).
[[nodiscard]] std::span<rule const> rules() noexcept;

// One specification's rules, sorted ascending by code.
[[nodiscard]] std::span<rule const> rules(specification spec) noexcept;

// The rule with this code, or nullptr where no rule carries it.
[[nodiscard]] rule const* find_rule(specification spec, std::string_view code) noexcept;

// Whether this rule is implemented
[[nodiscard]] std::optional<rule_state> state_of(
    specification spec, std::string_view code
) noexcept;

// The commit of arcanaland/specifications for this version
[[nodiscard]] std::string_view spec_revision(
    specification spec, std::uint8_t schema_major, std::uint8_t schema_minor = 0
) noexcept;

[[nodiscard,
  deprecated("pass a specification first; this overload is removed in the next minor release")]]
inline rule const* find_rule(std::string_view code) noexcept
{
    return find_rule(specification::deck, code);
}

[[nodiscard,
  deprecated("pass a specification first; this overload is removed in the next minor release")]]
inline std::optional<rule_state> state_of(std::string_view code) noexcept
{
    return state_of(specification::deck, code);
}

[[nodiscard,
  deprecated("pass a specification first; this overload is removed in the next minor release")]]
inline std::string_view spec_revision(std::uint8_t schema_major) noexcept
{
    return spec_revision(specification::deck, schema_major);
}

// A URL resolving to the cited section, built from the pin of that
// specification and version. Empty where there is no pin.
[[nodiscard]] std::string spec_url(spec_section section);

// The text one specification version's citations were read against.
struct spec_pin
{
    std::uint8_t schema_major;

    // A commit of arcanaland/specifications.
    std::string_view revision;

    // Its tag without the `deck/` prefix, such as `v1.0`; empty when untagged.
    std::string_view label;

    specification spec = specification::deck;
    std::uint8_t schema_minor = 0;
};

// Every pin, sorted ascending by (spec, schema_major, schema_minor).
[[nodiscard]] std::span<spec_pin const> spec_pins() noexcept;

// One finding about one deck.
struct diagnostic
{
    severity level;

    // The rule this finding came from.
    std::string_view code;

    // Short interpolated-message
    std::string message;

    // The canonical card ID this finding is about
    std::optional<std::string> card;

    // Deck-root-relative.
    std::optional<std::filesystem::path> path;

    // A dotted deck.toml or name-file key path, e.g.
    // "card_backs.designs.classic.image".
    std::optional<std::string> key;

    // The specification whose rule this finding came from.
    specification spec = specification::deck;
};

// Judge a deck against the catalogue.
//
// Runs every check and returns everything it finds.
[[nodiscard]] std::vector<diagnostic> validate(deck const& d);

}  // namespace arcana
