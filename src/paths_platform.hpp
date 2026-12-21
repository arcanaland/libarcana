// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <filesystem>

namespace arcana::detail
{

// Whose conventions place the per-user deck library
enum class path_convention
{
    xdg,
    macos,
    windows,
};

// Where the per-user deck library sits below a home directory
[[nodiscard]] std::filesystem::path deck_library_below_home(path_convention convention);

}  // namespace arcana::detail
