// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <filesystem>

namespace arcana::detail
{

// conventions for paths across linux/mac/windows
enum class path_convention
{
    xdg,
    macos,
    windows,
};

// Where the per-user deck library sits below a home directory
[[nodiscard]] std::filesystem::path deck_library_below_home(path_convention convention);

}  // namespace arcana::detail
