# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    library
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/deck ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/deck/arcana/library.hpp
        library_state.hpp
    SOURCES library.cpp
)

arcana_link_internal(
    arcana-library
    PUBLIC
        arcana-model
    PRIVATE
        arcana-loader
        arcana-lookup
        arcana-paths
        arcana-text
)
