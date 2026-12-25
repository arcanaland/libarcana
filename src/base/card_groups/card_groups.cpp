// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "card_groups.hpp"

#include <identifiers.hpp>

#include <algorithm>
#include <utility>

namespace arcana::data
{

namespace
{

std::optional<builtin_family> family_from(std::string_view name)
{
    if (name == "all")
        return builtin_family::all;
    if (name == "arcana")
        return builtin_family::arcana;
    if (name == "classes")
        return builtin_family::classes;
    if (name == "suits")
        return builtin_family::suits;
    if (name == "ranks")
        return builtin_family::ranks;

    return std::nullopt;
}

bool admits(builtin_family family, std::string_view member)
{
    switch (family)
    {
        case builtin_family::all:
            return member.empty();
        case builtin_family::arcana:
            return member == "major" || member == "minor";
        case builtin_family::classes:
            return member == "pip" || member == "court";
        case builtin_family::suits:
        case builtin_family::ranks:
            return data::is_custom_name(member);
    }

    return false;
}

// pip or court by rank key; empty for a custom rank
std::string_view class_of(std::string_view rank)
{
    auto const standard = rank_from_string(rank);
    if (!standard)
        return {};

    return *standard <= rank::ten ? "pip" : "court";
}

}  // namespace

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): the order a group key writes them
std::optional<builtin_group> builtin_group_from(std::string_view family, std::string_view member)
{
    auto const parsed = family_from(family);
    if (!parsed || !admits(*parsed, member))
        return std::nullopt;

    return builtin_group{.family = *parsed, .member = std::string{member}};
}

std::vector<builtin_group> groups_of(card_id const& id)
{
    std::vector<builtin_group> groups{{.family = builtin_family::all, .member = {}}};

    if (id.is_major())
    {
        groups.push_back({.family = builtin_family::arcana, .member = "major"});
        return groups;
    }

    groups.push_back({.family = builtin_family::arcana, .member = "minor"});

    std::string rank = rank_key(id);

    if (auto const cls = class_of(rank); !cls.empty())
        groups.push_back({.family = builtin_family::classes, .member = std::string{cls}});

    groups.push_back({.family = builtin_family::suits, .member = suit_key(id)});
    groups.push_back({.family = builtin_family::ranks, .member = std::move(rank)});

    return groups;
}

std::vector<card_id> members_of(builtin_group const& group, std::span<card_id const> deck)
{
    std::vector<card_id> members;

    for (card_id const& id : deck)
    {
        auto const groups = groups_of(id);
        if (std::ranges::find(groups, group) != groups.end())
            members.push_back(id);
    }

    return members;
}

}  // namespace arcana::data
