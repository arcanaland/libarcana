// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/surrogate.hpp>

#include <format>
#include <string>

namespace arcana
{

std::string rgb8::to_hex() const
{
    return std::format("#{:02x}{:02x}{:02x}", r, g, b);
}

}  // namespace arcana
