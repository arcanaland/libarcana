# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

add_subdirectory(core)
add_subdirectory(checks)

arcana_add_internal_library(
    deck-validation
    HEADERS
        deck_checks.hpp
        deck_rules.hpp
    SOURCES validate.cpp
)

arcana_link_internal(
    arcana-deck-validation
    PUBLIC
        arcana-deck-validation-core
        arcana-check-ansi
        arcana-check-backs
        arcana-check-cards
        arcana-check-deck
        arcana-check-ids
        arcana-check-images
        arcana-check-names
        arcana-check-surrogate
)
