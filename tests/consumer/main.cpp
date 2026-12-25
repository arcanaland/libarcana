// SPDX-FileCopyrightText: 2026 Adam Fidel
// SPDX-License-Identifier: MIT

#include <arcana/esoterica/loader.hpp>
#include <arcana/version.hpp>

#include <cstdio>

int main()
{
    std::printf("%s\n", arcana::library_version().data());

    auto const missing = arcana::esoterica::load_commentary("no-such-file.toml");
    if (missing || missing.error().code != arcana::error_code::not_found)
        return 1;

    return arcana::library_version() == ARCANA_EXPECTED_VERSION ? 0 : 1;
}
