# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    deck-validation-core
    HEADERS
        assets.hpp
        context.hpp
        facts.hpp
        probe.hpp
        spec.hpp
        tree.hpp
    SOURCES
        assets.cpp
        facts.cpp
        probe.cpp
        spec.cpp
        tree.cpp
)

arcana_link_internal(arcana-deck-validation-core PUBLIC arcana-model arcana-validation)
target_link_libraries(arcana-deck-validation-core PUBLIC tomlplusplus::tomlplusplus)
target_compile_definitions(arcana-deck-validation-core PUBLIC TOML_EXCEPTIONS=0)

arcana_link_internal(
    arcana-deck-validation-core
    PRIVATE
        arcana-text
        arcana-identifiers
        arcana-imagesig
        arcana-vocab
)
