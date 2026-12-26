// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <scratch_dir.hpp>
#include <targets.hpp>

#include <arcana/loader.hpp>
#include <arcana/validation.hpp>

#include <cstdlib>

void arcana::fuzz::deck(std::span<std::byte const> input)
{
    static scratch_dir const root{"deck"};
    static_cast<void>(root.write("deck.toml", input));

    auto const loaded = load_deck(root.path());
    if (!loaded)
        return;

    for (auto const& found : validate(*loaded))
        if (find_rule(found.spec, found.code) == nullptr)
            std::abort();
}
