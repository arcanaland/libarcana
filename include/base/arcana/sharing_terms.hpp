// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace arcana
{

// The redistribution and derivation keys of a deck or a commentary
enum class sharing_terms : std::uint8_t
{
    unstated,
    full,

    // Decks only.
    surrogate,

    none,
};

}  // namespace arcana
