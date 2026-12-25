// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/card.hpp>
#include <arcana/error.hpp>
#include <arcana/surrogate.hpp>

#include <expected>
#include <filesystem>
#include <optional>
#include <string_view>

namespace arcana::detail
{

// Relative to the deck root
[[nodiscard]] std::expected<std::filesystem::path, error> surrogate_path(
    card_id const& id, std::optional<std::string_view> variant_key = std::nullopt
);

// Relative to the deck root
[[nodiscard]] std::expected<std::filesystem::path, error> surrogate_back_path(
    std::string_view design_key
);

// Replaces path atomically
[[nodiscard]] std::expected<void, error> write_surrogate_file(
    std::filesystem::path const& path, surrogate_file const& surrogate
);

}  // namespace arcana::detail
