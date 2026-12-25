// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <string_view>

namespace arcana::esoterica
{

// True for a passage key the specification defines, or its reversed form
//
// @param key The full dotted key, e.g. "advice.work" or "reversed.text"
[[nodiscard]] bool is_registered_passage(std::string_view key) noexcept;

// True for a correspondence key the specification defines
[[nodiscard]] bool is_registered_correspondence(std::string_view key) noexcept;

}  // namespace arcana::esoterica
