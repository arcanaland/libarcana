// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <input_text.hpp>
#include <targets.hpp>

#include <language_tag.hpp>

#include <cstdlib>

void arcana::fuzz::language_tag(std::span<std::byte const> input)
{
    auto const tag = text_of(input);

    // Called for ill-formed tags too
    auto const canonical = data::canonicalize_language_tag(tag);

    if (!data::is_well_formed_language_tag(tag))
        return;

    if (data::canonicalize_language_tag(canonical) != canonical)
        std::abort();

    if (!data::is_canonical_language_tag(canonical))
        std::abort();
}
