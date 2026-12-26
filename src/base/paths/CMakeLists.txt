# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    paths
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/base ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/base/arcana/paths.hpp
        paths_platform.hpp
    SOURCES paths.cpp
)
