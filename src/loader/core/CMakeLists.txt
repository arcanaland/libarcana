# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# TOML-to-model plumbing shared by both schema majors.
arcana_add_internal_library(
    loader-core
    HEADERS
        deck_schema_version.hpp
        document.hpp
        manifest.hpp
        names.hpp
        ordering.hpp
        standard_cards.hpp
    SOURCES
        deck_schema_version.cpp
        document.cpp
        names.cpp
        ordering.cpp
)

arcana_link_internal(arcana-loader-core PUBLIC arcana-model arcana-toml PRIVATE arcana-text)
