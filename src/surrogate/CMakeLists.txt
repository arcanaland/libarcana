# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# The type is in arcana-model's headers, since card.hpp carries it
arcana_add_internal_library(
    surrogate
    SOURCES surrogate.cpp
)

arcana_link_internal(arcana-surrogate PUBLIC arcana-model)
target_link_libraries(arcana-surrogate PRIVATE tomlplusplus::tomlplusplus)
target_compile_definitions(arcana-surrogate PRIVATE TOML_EXCEPTIONS=0)
