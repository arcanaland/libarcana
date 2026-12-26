# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    esoterica-model
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/esoterica ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/esoterica/arcana/esoterica/commentary.hpp
        commentary_impl.hpp
    SOURCES commentary.cpp
)

arcana_link_internal(
    arcana-esoterica-model PUBLIC arcana-card_id arcana-sharing_terms PRIVATE arcana-lookup
)
