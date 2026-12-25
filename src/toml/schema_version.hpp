// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace arcana::detail
{

struct schema_version
{
    std::uint32_t major;
    std::uint32_t minor;
};

// Two decimal integers separated by a dot, or nullopt
[[nodiscard]] std::optional<schema_version> parse_schema_version(std::string_view text);

}  // namespace arcana::detail
