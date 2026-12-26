// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/deck.hpp>

#include <string>
#include <unordered_map>

namespace arcana::detail
{

// The memoized loads
struct deck_cache
{
    std::unordered_map<std::string, deck> loaded;
};

}  // namespace arcana::detail
