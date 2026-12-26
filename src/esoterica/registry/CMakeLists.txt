# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    esoterica-registry
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/esoterica ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/esoterica/arcana/esoterica/registry.hpp
        key_registry.hpp
    SOURCES registry.cpp
)
