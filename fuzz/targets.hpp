// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

// Each target takes one input and aborts where a property does not hold. Never
// assert: the build sets NDEBUG.
namespace arcana::fuzz
{

void language_tag(std::span<std::byte const> input);
void spdx_expression(std::span<std::byte const> input);
void identifiers(std::span<std::byte const> input);
void hex_color(std::span<std::byte const> input);
void image_signature(std::span<std::byte const> input);
void deck(std::span<std::byte const> input);
void surrogate(std::span<std::byte const> input);

struct target
{
    // Also the name of its directory under inputs/
    std::string_view name;

    void (*run)(std::span<std::byte const> input);
};

inline constexpr auto targets = std::to_array<target>({
    {.name = "language_tag", .run = language_tag},
    {.name = "spdx_expression", .run = spdx_expression},
    {.name = "identifiers", .run = identifiers},
    {.name = "hex_color", .run = hex_color},
    {.name = "image_signature", .run = image_signature},
    {.name = "deck", .run = deck},
    {.name = "surrogate", .run = surrogate},
});

}  // namespace arcana::fuzz
