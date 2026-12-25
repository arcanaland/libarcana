// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "schema_version.hpp"

#include <text.hpp>

#include <charconv>
#include <system_error>

namespace arcana::detail
{

namespace
{

// from_chars alone is too permissive
std::optional<std::uint32_t> decimal_integer(std::string_view text)
{
    if (text.empty())
        return std::nullopt;

    for (char const c : text)
        if (c < '0' || c > '9')
            return std::nullopt;

    std::uint32_t value = 0;
    auto const [_, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (ec != std::errc{})
        return std::nullopt;

    return value;
}

}  // namespace

std::optional<schema_version> parse_schema_version(std::string_view text)
{
    auto const parts = cut(text, '.');
    auto const major = parts ? decimal_integer(parts->first) : std::nullopt;
    auto const minor = parts ? decimal_integer(parts->second) : std::nullopt;

    if (!major || !minor)
        return std::nullopt;

    return schema_version{.major = *major, .minor = *minor};
}

}  // namespace arcana::detail
