# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    surrogate
    HEADERS writer.hpp
    SOURCES extract.cpp surrogate.cpp writer.cpp
)

arcana_link_internal(
    arcana-surrogate
    PUBLIC
        arcana-model
    PRIVATE
        arcana-atomic_file
        arcana-palette
        arcana-text
        arcana-version
)
target_link_libraries(arcana-surrogate PRIVATE tomlplusplus::tomlplusplus)
target_compile_definitions(arcana-surrogate PRIVATE TOML_EXCEPTIONS=0)
