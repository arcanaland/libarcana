// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card_id.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace arcana::data
{

// The builtin group families
enum class builtin_family : std::uint8_t
{
    all,
    arcana,
    classes,
    suits,
    ranks,
};

struct builtin_group
{
    builtin_family family = builtin_family::all;

    // major/minor, pip/court, or the suit or rank key
    std::string member;

    friend bool operator==(builtin_group const&, builtin_group const&) = default;
};

// Parse a builtin group from a string
[[nodiscard]] std::optional<builtin_group> builtin_group_from(
    std::string_view family, std::string_view member
);

// Every builtin group a card belongs to
[[nodiscard]] std::vector<builtin_group> groups_of(card_id const& id);

// The cards of deck in group, in deck's order
[[nodiscard]] std::vector<card_id> members_of(
    builtin_group const& group, std::span<card_id const> deck
);

}  // namespace arcana::data
