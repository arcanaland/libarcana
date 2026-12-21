// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

// Replacing a file so a reader sees the old one or the new one, never a part

#include <arcana/error.hpp>

#include <expected>
#include <filesystem>
#include <string_view>

namespace arcana::detail
{

// An io_error reading "<path>: <what>"
[[nodiscard]] std::unexpected<error> io_failure(
    std::filesystem::path const& path, std::string_view what
);

// Replaces `path` with `bytes`, creating its directories
[[nodiscard]] std::expected<void, error> replace_file_contents(
    std::filesystem::path const& path, std::string_view bytes
);

// Replaces `path` with a copy of `source`, creating its directories
[[nodiscard]] std::expected<void, error> replace_file_with_copy(
    std::filesystem::path const& path, std::filesystem::path const& source
);

}  // namespace arcana::detail
