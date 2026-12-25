// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <input_text.hpp>
#include <targets.hpp>

#include <arcana/color.hpp>

#include <cstdlib>

void arcana::fuzz::hex_color(std::span<std::byte const> input)
{
    auto const text = text_of(input);

    auto const color = rgb8::from_hex(text);
    if (!color)
        return;

    auto const printed = color->to_hex();
    if (printed != text || rgb8::from_hex(printed) != color)
        std::abort();
}
