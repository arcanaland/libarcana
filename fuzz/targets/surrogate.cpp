// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <scratch_dir.hpp>
#include <targets.hpp>

#include <arcana/surrogate.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <span>

namespace
{

// to_toml() rounds a weight to three decimals
bool rounds_to(double weight, double written)
{
    constexpr double tolerance = 0.0005 + 1e-9;
    return std::abs(weight - written) <= tolerance;
}

}  // namespace

void arcana::fuzz::surrogate(std::span<std::byte const> input)
{
    static scratch_dir const root{"surrogate"};

    auto const first = read_surrogate_file(root.write("surrogate.toml", input));
    if (!first)
        return;

    // The writer is stricter than the reader, so it may refuse
    auto const text = first->to_toml();
    if (!text)
        return;

    auto const second =
        read_surrogate_file(root.write("surrogate.toml", std::as_bytes(std::span{*text})));
    if (!second)
        std::abort();

    if (second->palette != first->palette || second->thumbhash != first->thumbhash)
        std::abort();

    if (!std::ranges::equal(first->palette_weights, second->palette_weights, rounds_to))
        std::abort();

    if (second->to_toml() != *text)
        std::abort();
}
