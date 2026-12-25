# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    model
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/arcana/card.hpp
        ${PROJECT_SOURCE_DIR}/include/arcana/deck.hpp
        ${PROJECT_SOURCE_DIR}/include/arcana/error.hpp
        ${PROJECT_SOURCE_DIR}/include/arcana/sharing_terms.hpp
        ${PROJECT_SOURCE_DIR}/include/arcana/surrogate.hpp
        deck_state.hpp
        image_selection.hpp
    SOURCES
        card.cpp
        deck.cpp
        image_selection.cpp
)

arcana_link_internal(arcana-model PUBLIC arcana-color PRIVATE arcana-identifiers arcana-lookup arcana-text)
