// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

// Which revision of each specification version's text the citations were read
// against, and where that text lives.

#pragma once

#include <arcana/validation.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <utility>

namespace arcana::validation
{

struct pinned_text
{
    specification spec;
    std::uint8_t schema_major;
    std::uint8_t schema_minor;

    // The repository, minus the revision and the filename.
    std::string_view repository;

    std::string_view revision;
    std::string_view label;
    std::string_view file;
};

inline constexpr std::array pinned_texts{
    pinned_text{
        .spec = specification::deck,
        .schema_major = 1,
        .schema_minor = 0,
        .repository = "https://github.com/arcanaland/specifications",
        .revision = "5396d0acb378a7d4b7fe139b4918c1f0f5627198",
        .label = "v1.0",
        .file = "DECK.md",
    },
    pinned_text{
        .spec = specification::deck,
        .schema_major = 2,
        .schema_minor = 0,
        .repository = "https://github.com/arcanaland/specifications",
        .revision = "89403cbcda43d9b13f524399809e7dd938685b61",
        .label = "v2.0-rc.2",
        .file = "DECK.md",
    },
};

using pin_key = std::tuple<specification, std::uint8_t, std::uint8_t>;

[[nodiscard]] constexpr pin_key key_of(pinned_text const& pin) noexcept
{
    return {pin.spec, pin.schema_major, pin.schema_minor};
}

static_assert(
    std::ranges::is_sorted(pinned_texts, {}, key_of) &&
        std::ranges::adjacent_find(pinned_texts, {}, key_of) == pinned_texts.end(),
    "pins must be strictly ascending by (spec, schema_major, schema_minor)"
);

// The same pins, as the public record.
inline constexpr auto public_pins = []
{
    std::array<spec_pin, pinned_texts.size()> out{};
    for (std::size_t i = 0; i < pinned_texts.size(); ++i)
        out[i] = spec_pin{
            .schema_major = pinned_texts[i].schema_major,
            .revision = pinned_texts[i].revision,
            .label = pinned_texts[i].label,
            .spec = pinned_texts[i].spec,
            .schema_minor = pinned_texts[i].schema_minor,
        };
    return out;
}();

// Whether this file pins any text for this version.
[[nodiscard]] constexpr bool has_pin(
    specification spec, std::uint8_t schema_major, std::uint8_t schema_minor
) noexcept
{
    return std::ranges::find(pinned_texts, pin_key{spec, schema_major, schema_minor}, key_of) !=
           pinned_texts.end();
}

// The pin for this version.
[[nodiscard]] constexpr pinned_text const& pin_for(
    specification spec, std::uint8_t schema_major, std::uint8_t schema_minor
) noexcept
{
    auto const found =
        std::ranges::find(pinned_texts, pin_key{spec, schema_major, schema_minor}, key_of);
    if (found == pinned_texts.end())
        std::unreachable();

    return *found;
}

}  // namespace arcana::validation
