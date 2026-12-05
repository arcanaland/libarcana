# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# The type is in arcana-model's headers, since card.hpp carries it. The
# generated root is here for the version the writer's header line names.
arcana_add_internal_library(
    surrogate
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_BINARY_DIR}/generated/include
    HEADERS writer.hpp ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp
    SOURCES surrogate.cpp writer.cpp
)

arcana_link_internal(arcana-surrogate PUBLIC arcana-model)
target_link_libraries(arcana-surrogate PRIVATE tomlplusplus::tomlplusplus)
target_compile_definitions(arcana-surrogate PRIVATE TOML_EXCEPTIONS=0)
