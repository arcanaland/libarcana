// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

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

// The input as text, for a target whose entry point takes a string
[[nodiscard]] inline std::string_view text_of(std::span<std::byte const> input) noexcept
{
    return {reinterpret_cast<char const*>(input.data()), input.size()};
}

}  // namespace arcana::fuzz
