# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

add_subdirectory(base)
add_subdirectory(validation)
add_subdirectory(deck)
add_subdirectory(esoterica)

add_library(arcana)
add_library(arcana::arcana ALIAS arcana)

target_sources(
    arcana
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            ${PROJECT_SOURCE_DIR}/include/base
            ${PROJECT_SOURCE_DIR}/include/deck
            ${PROJECT_SOURCE_DIR}/include/esoterica
            ${PROJECT_SOURCE_DIR}/include/validation
            ${PROJECT_BINARY_DIR}/generated/include
        FILES
            ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp
            ${PROJECT_SOURCE_DIR}/include/base/arcana/error.hpp
            ${PROJECT_SOURCE_DIR}/include/base/arcana/paths.hpp
            ${PROJECT_SOURCE_DIR}/include/deck/arcana/card.hpp
            ${PROJECT_SOURCE_DIR}/include/base/arcana/card_id.hpp
            ${PROJECT_SOURCE_DIR}/include/base/arcana/color.hpp
            ${PROJECT_SOURCE_DIR}/include/base/arcana/seating.hpp
            ${PROJECT_SOURCE_DIR}/include/base/arcana/sharing_terms.hpp
            ${PROJECT_SOURCE_DIR}/include/deck/arcana/surrogate.hpp
            ${PROJECT_SOURCE_DIR}/include/deck/arcana/assets.hpp
            ${PROJECT_SOURCE_DIR}/include/deck/arcana/deck.hpp
            ${PROJECT_SOURCE_DIR}/include/deck/arcana/loader.hpp
            ${PROJECT_SOURCE_DIR}/include/deck/arcana/library.hpp
            ${PROJECT_SOURCE_DIR}/include/validation/arcana/validation.hpp
            ${PROJECT_SOURCE_DIR}/include/esoterica/arcana/esoterica/commentary.hpp
            ${PROJECT_SOURCE_DIR}/include/esoterica/arcana/esoterica/loader.hpp
            ${PROJECT_SOURCE_DIR}/include/esoterica/arcana/esoterica/registry.hpp
    PRIVATE
        version.cpp
        validation.cpp
)

target_compile_features(arcana PUBLIC cxx_std_26)

arcana_link_internal(
    arcana
    PRIVATE
        arcana-version
        arcana-error
        arcana-sharing_terms
        arcana-identifiers
        arcana-imagesig
        arcana-color
        arcana-palette
        arcana-spdx
        arcana-bcp47
        arcana-uri
        arcana-paths
        arcana-toml
        arcana-card_id
        arcana-model
        arcana-atomic_file
        arcana-surrogate
        arcana-vocab
        arcana-assets
        arcana-card_groups
        arcana-seating
        arcana-discovery
        arcana-text
        arcana-lookup
        arcana-loader-core
        arcana-loader-v1
        arcana-loader-v2
        arcana-loader
        arcana-library
        arcana-esoterica-registry
        arcana-esoterica-model
        arcana-esoterica-loader
        arcana-validation
        arcana-deck-validation-core
        arcana-check-ansi
        arcana-check-backs
        arcana-check-cards
        arcana-check-deck
        arcana-check-ids
        arcana-check-images
        arcana-check-names
        arcana-check-surrogate
        arcana-deck-validation
)

# BUILD_INTERFACE so we keep toml++ out of the exports
target_link_libraries(arcana PRIVATE $<BUILD_INTERFACE:tomlplusplus::tomlplusplus>)
target_compile_definitions(arcana PRIVATE TOML_EXCEPTIONS=0)

# PIC is required for the shared build and for linking this archive into a Python
# extension module. Keeps toml++'s symbols out of the dynamic symbol table
set_target_properties(
    arcana
    PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
)
