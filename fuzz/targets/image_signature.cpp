// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <targets.hpp>

#include <image_signature.hpp>

void arcana::fuzz::image_signature(std::span<std::byte const> input)
{
    static_cast<void>(data::sniff_image_format(input));
}
