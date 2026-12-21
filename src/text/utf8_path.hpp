// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace arcana
{

[[nodiscard]] inline std::string utf8_of(std::filesystem::path const& path)
{
    auto const bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}

// Like utf8_of but with / as separator
[[nodiscard]] inline std::string generic_utf8_of(std::filesystem::path const& path)
{
    auto const bytes = path.generic_u8string();
    return {bytes.begin(), bytes.end()};
}

[[nodiscard]] inline std::filesystem::path path_from_utf8(std::string_view text)
{
    return std::filesystem::path{std::u8string{text.begin(), text.end()}};
}

}  // namespace arcana
