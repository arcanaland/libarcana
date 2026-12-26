// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/library.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace arcana::detail
{

// A scan of the library roots
struct library_snapshot
{
    std::vector<std::filesystem::path> roots;
    std::optional<std::filesystem::path> reference_path;
    std::vector<std::string> languages;

    std::vector<deck_summary> decks;
    std::vector<malformed_deck> malformed;
    std::optional<deck_summary> reference;
};

}  // namespace arcana::detail
