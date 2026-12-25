# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# Before the subdirectories: arcana-surrogate names the generated header too
configure_file(${PROJECT_SOURCE_DIR}/include/arcana/version.hpp.in
               ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp @ONLY)

add_subdirectory(error)
add_subdirectory(sharing_terms)
add_subdirectory(text)
add_subdirectory(lookup)
add_subdirectory(identifiers)
add_subdirectory(imagesig)
add_subdirectory(color)
add_subdirectory(palette)
add_subdirectory(spdx)
add_subdirectory(bcp47)
add_subdirectory(uri)
add_subdirectory(paths)
add_subdirectory(toml)
add_subdirectory(card_id)
add_subdirectory(model)
add_subdirectory(atomic_file)
add_subdirectory(surrogate)
add_subdirectory(vocab)
add_subdirectory(assets)
add_subdirectory(card_groups)
add_subdirectory(seating)
add_subdirectory(discovery)
add_subdirectory(loader)
add_subdirectory(library)
add_subdirectory(esoterica)
add_subdirectory(validation)

add_library(arcana)
add_library(arcana::arcana ALIAS arcana)

target_sources(
    arcana
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            ${PROJECT_SOURCE_DIR}/include
            ${PROJECT_BINARY_DIR}/generated/include
        FILES
            ${PROJECT_BINARY_DIR}/generated/include/arcana/version.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/error.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/paths.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/card.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/card_id.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/color.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/sharing_terms.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/surrogate.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/assets.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/deck.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/loader.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/library.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/validation.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/esoterica/commentary.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/esoterica/loader.hpp
            ${PROJECT_SOURCE_DIR}/include/arcana/esoterica/registry.hpp
    PRIVATE
        version.cpp
        validation.cpp
)

target_compile_features(arcana PUBLIC cxx_std_26)

arcana_link_internal(
    arcana
    PRIVATE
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
        arcana-validation-core
        arcana-check-ansi
        arcana-check-backs
        arcana-check-cards
        arcana-check-deck
        arcana-check-ids
        arcana-check-images
        arcana-check-names
        arcana-check-surrogate
        arcana-validation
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
