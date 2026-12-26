// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include "finding.hpp"

#include <algorithm>
#include <tuple>
#include <utility>
#include <vector>

namespace arcana::validation
{

diagnostic diagnostic_of(rule const& r, finding what)
{
    return {
        .level = r.default_level,
        .code = r.code,
        .message = std::move(what.message),
        .card = std::move(what.card),
        .path = std::move(what.path),
        .key = std::move(what.key),
        .spec = r.spec,
    };
}

void sort_diagnostics(std::vector<diagnostic>& found)
{
    std::ranges::sort(
        found,
        [](diagnostic const& left, diagnostic const& right)
        {
            return std::tie(left.spec, left.code, left.card, left.path, left.key, left.message) <
                   std::tie(
                       right.spec, right.code, right.card, right.path, right.key, right.message
                   );
        }
    );
}

}  // namespace arcana::validation
