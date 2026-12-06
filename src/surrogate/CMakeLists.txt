# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    surrogate
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_BINARY_DIR}/generated/include
    HEADERS oklab.hpp writer.hpp ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp
    SOURCES extract.cpp oklab.cpp surrogate.cpp writer.cpp
)

arcana_link_internal(arcana-surrogate PUBLIC arcana-model)
target_link_libraries(arcana-surrogate PRIVATE tomlplusplus::tomlplusplus)
target_compile_definitions(arcana-surrogate PRIVATE TOML_EXCEPTIONS=0)

# Clang contracts to FMA by default, which changes the extracted palette's bits
target_compile_options(arcana-surrogate PRIVATE -ffp-contract=off)
