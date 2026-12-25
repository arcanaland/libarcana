// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/esoterica/commentary.hpp>

#include <commentary_impl.hpp>
#include <lookup.hpp>

namespace arcana::esoterica
{

namespace
{

std::string_view family_name(group_family family) noexcept
{
    switch (family)
    {
        case group_family::all:
            return "all";
        case group_family::arcana:
            return "arcana";
        case group_family::classes:
            return "classes";
        case group_family::suits:
            return "suits";
        case group_family::ranks:
            return "ranks";
        case group_family::custom:
            return "custom";
        case group_family::identified:
            break;
    }

    return {};
}

}  // namespace

std::string_view commentary_metadata::effective_language() const noexcept
{
    return default_language ? std::string_view{*default_language} : "en";
}

std::string group_id::to_key() const
{
    if (family == group_family::identified)
        return member;

    std::string key{family_name(family)};
    if (family != group_family::all)
    {
        key += '.';
        key += member;
    }

    return key;
}

std::filesystem::path const& commentary::path() const noexcept
{
    return impl_->path;
}

commentary_metadata const& commentary::metadata() const noexcept
{
    return impl_->metadata;
}

std::span<card_entry const> commentary::cards() const noexcept
{
    return impl_->cards;
}

std::span<group_entry const> commentary::groups() const noexcept
{
    return impl_->groups;
}

std::optional<card_entry> commentary::find_card(card_id const& id) const
{
    // TODO(future): benchmark whether this linear scan is good enough vs a
    // dense map (fixed 78 entries + overflow) vs a sparse map
    return find_by(impl_->cards, id, &card_entry::id);
}

std::optional<group_entry> commentary::find_group(group_id const& id) const
{
    // this linear scan is probably fine since there shouldn't be too many groups
    return find_by(impl_->groups, id, &group_entry::id);
}

}  // namespace arcana::esoterica
