# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    esoterica-loader
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/esoterica ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/esoterica/arcana/esoterica/loader.hpp
        commentary_reader.hpp
    SOURCES commentary_reader.cpp
)

arcana_link_internal(
    arcana-esoterica-loader
    PUBLIC
        arcana-esoterica-model
        arcana-toml
    PRIVATE
        arcana-card_groups
        arcana-identifiers
        arcana-lookup
        arcana-text
)
