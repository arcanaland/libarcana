# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    model
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/deck ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/deck/arcana/card.hpp
        ${PROJECT_SOURCE_DIR}/include/deck/arcana/deck.hpp
        ${PROJECT_SOURCE_DIR}/include/deck/arcana/surrogate.hpp
        deck_state.hpp
        image_selection.hpp
    SOURCES
        card.cpp
        deck.cpp
        image_selection.cpp
)

arcana_link_internal(
    arcana-model
    PUBLIC
        arcana-card_id
        arcana-color
        arcana-error
        arcana-sharing_terms
    PRIVATE
        arcana-lookup
        arcana-text
)
