// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <input_text.hpp>
#include <targets.hpp>

#include <spdx_expression.hpp>

void arcana::fuzz::spdx_expression(std::span<std::byte const> input)
{
    static_cast<void>(data::check_spdx_expression(text_of(input)));
}
