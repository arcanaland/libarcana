// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#pragma once

#include <arcana/esoterica/commentary.hpp>

#include <filesystem>
#include <memory>
#include <utility>
#include <vector>

namespace arcana::esoterica::detail
{

// The parsed file
struct commentary_document;

// Everything a load produces
struct commentary_impl
{
    std::filesystem::path path;
    commentary_metadata metadata;

    // Both in document order
    std::vector<card_entry> cards;
    std::vector<group_entry> groups;

    // So toml++ stays out of the public header
    std::shared_ptr<commentary_document const> document;
};

struct commentary_builder
{
    [[nodiscard]] static commentary make(commentary_impl&& impl)
    {
        return commentary{std::make_shared<commentary_impl const>(std::move(impl))};
    }
};

}  // namespace arcana::esoterica::detail
