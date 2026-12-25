// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/esoterica/registry.hpp>

#include "key_registry.hpp"

#include <algorithm>

namespace arcana::esoterica
{

bool is_registered_passage(std::string_view key) noexcept
{
    constexpr std::string_view reversed{"reversed."};

    // The prefix applies once
    if (key.starts_with(reversed))
        key.remove_prefix(reversed.size());

    return std::ranges::find(detail::passage_registry, key) != detail::passage_registry.end();
}

bool is_registered_correspondence(std::string_view key) noexcept
{
    return std::ranges::find(detail::correspondence_registry, key) !=
           detail::correspondence_registry.end();
}

}  // namespace arcana::esoterica
