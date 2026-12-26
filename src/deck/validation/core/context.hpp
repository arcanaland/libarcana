// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <finding.hpp>

#include <arcana/deck.hpp>
#include <arcana/validation.hpp>

#include <toml++/toml.hpp>

#include <filesystem>
#include <span>
#include <utility>
#include <vector>

namespace arcana::validation
{

// a regular file inside a deck root.
struct deck_file
{
    // Deck-root-relative.
    std::filesystem::path relative;
    std::filesystem::path absolute;
};

struct deck_facts;

struct check_context
{
    deck const& d;

    // The deck's own tree
    std::span<deck_file const> files;

    // deck.toml as parsed
    toml::table const& doc;

    // The document and tree
    deck_facts const& facts;

    // The rule being run.
    rule const& r;

    std::vector<diagnostic>& out;

    void report(finding what) const
    {
        out.push_back(diagnostic_of(r, std::move(what)));
    }
};

using check_fn = void (*)(check_context const&);

}  // namespace arcana::validation
