# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    toml
    HEADERS
        schema_version.hpp
        toml_file.hpp
        toml_read.hpp
    SOURCES
        schema_version.cpp
        toml_file.cpp
)

arcana_link_internal(arcana-toml PRIVATE arcana-text)
target_link_libraries(arcana-toml PUBLIC tomlplusplus::tomlplusplus)
target_compile_definitions(arcana-toml PUBLIC TOML_EXCEPTIONS=0)
