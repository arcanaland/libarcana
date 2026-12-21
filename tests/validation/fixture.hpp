// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/deck.hpp>
#include <arcana/loader.hpp>
#include <arcana/validation.hpp>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <filesystem>
#include <string_view>
#include <vector>

namespace arcana_test
{

// Every fixture deck the corpus has. A directory missing from this list is
// invisible to the coverage test, so we must list all our stuff here
constexpr std::array<std::string_view, 33> validation_fixtures{
    "validation/ansi/ansi-outside-root-error",
    "validation/backs/backs-valid",
    "validation/backs/default-by-collation-error",
    "validation/backs/design-keys-error",
    "validation/backs/ignored-back-files-error",
    "validation/backs/unknown-back-references-error",
    "validation/cards/artwork-error",
    "validation/cards/entry-facets-error",
    "validation/cards/exclusions-error",
    "validation/cards/positions-error",
    "validation/cards/rank-lists-error",
    "validation/cards/suit-rank-table-error",
    "validation/cards/v1-exclusion-image-error",
    "validation/cards/v1-positions-error",
    "validation/deck/link-without-url-error",
    "validation/deck/missing-name-version-error",
    "validation/deck/relation-without-target-error",
    "validation/ids/card-references-error",
    "validation/ids/cards-key-path-error",
    "validation/ids/conflicting-relation-error",
    "validation/ids/custom-names-error",
    "validation/ids/fragment-error",
    "validation/ids/identifier-shape-error",
    "validation/ids/identifiers-error",
    "validation/ids/identifiers-valid",
    "validation/ids/no-identifier-error",
    "validation/ids/pattern-target-error",
    "validation/ids/reserved-rank-file-error",
    "validation/images/images-valid",
    "validation/images/not-baseline-error",
    "validation/images/outside-roots-error",
    "validation/images/root-lookalike-error",
    "validation/images/stem-collisions-error",
};

// Load a fixture deck and run the full catalogue over it.
inline std::vector<arcana::diagnostic> validate_fixture(std::string_view relative)
{
    auto loaded = arcana::load_deck(std::filesystem::path{FIXTURES_DIR} / relative);
    REQUIRE(loaded.has_value());
    return arcana::validate(*loaded);
}

inline std::vector<std::string_view> codes_of(std::vector<arcana::diagnostic> const& found)
{
    std::vector<std::string_view> codes;
    codes.reserve(found.size());
    for (auto const& one : found)
        codes.push_back(one.code);

    return codes;
}

}  // namespace arcana_test
