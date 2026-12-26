# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

configure_file(${PROJECT_SOURCE_DIR}/include/base/arcana/version.hpp.in
               ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp @ONLY)

arcana_add_internal_library(
    version
    BASE_DIRS ${PROJECT_BINARY_DIR}/generated/include
    HEADERS ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp
)
