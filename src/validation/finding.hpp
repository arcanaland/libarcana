// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/validation.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace arcana::validation
{

// What a check reports.
struct finding
{
    std::string message;
    std::optional<std::string> card;
    std::optional<std::filesystem::path> path;
    std::optional<std::string> key;
};

// A finding as the public record of the rule it breaks
[[nodiscard]] diagnostic diagnostic_of(rule const& r, finding what);

// Ascending by (spec, code, card, path, key, message)
void sort_diagnostics(std::vector<diagnostic>& found);

}  // namespace arcana::validation
