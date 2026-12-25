// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <string_view>

namespace arcana::esoterica::detail
{

// ESOTERICA.md#52-the-passage-registry
inline constexpr auto passage_registry = std::to_array<std::string_view>({
    "text",
    "keywords",
    "theme",
    "light",
    "shadow",
    "questions",
    "affirmation",
    "story",
    "personality",
    "approach",
    "advice.relationships",
    "advice.work",
    "advice.spirituality",
    "advice.personal_growth",
    "advice.fortune_telling",
    "advice.timing",
});

// ESOTERICA.md#62-the-correspondence-registry
inline constexpr auto correspondence_registry = std::to_array<std::string_view>({
    "element",
    "number",
    "astrology",
    "planet",
    "zodiac",
    "decan",
    "season",
    "direction",
    "color",
    "archetype",
    "hebrew_letter",
    "hebrew_letter_meaning",
    "hebrew_letter_value",
});

}  // namespace arcana::esoterica::detail
