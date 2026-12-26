# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

find_package(Catch2 3 REQUIRED)
include(Catch)

include(${CMAKE_CURRENT_SOURCE_DIR}/corpus.cmake)
include(${PROJECT_SOURCE_DIR}/cmake/test-helpers.cmake)

add_subdirectory(data)
add_subdirectory(esoterica)
add_subdirectory(loader)
add_subdirectory(validation)

arcana_add_test(version_test LIBS arcana::arcana)
# paths_platform.hpp is arcana-paths's internal header
arcana_add_test(paths_test LIBS arcana::arcana INCLUDES ${PROJECT_SOURCE_DIR}/src/base/paths)
arcana_add_test(card_test LIBS arcana::arcana)
arcana_add_test(surrogate_file_test LIBS arcana::arcana
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/loader)
# writer.hpp is arcana-surrogate's internal header
arcana_add_test(surrogate_write_test LIBS arcana::arcana
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/loader ${PROJECT_SOURCE_DIR}/src/deck/surrogate)
arcana_add_test(surrogate_extract_test LIBS arcana::arcana
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/loader)
arcana_add_test(assets_write_test LIBS arcana::arcana
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/loader)
# Every header it tests is arcana-palette's internal header
arcana_add_test(palette_test LIBS arcana::arcana INCLUDES ${PROJECT_SOURCE_DIR}/src/base/palette)
# support/empty_deck.hpp reaches for detail::deck_state, which is arcana-model's
arcana_add_test(deck_test LIBS arcana::arcana
    INCLUDES ${PROJECT_SOURCE_DIR}/src/deck/model)
arcana_add_test(validation_test LIBS arcana::arcana
    INCLUDES ${PROJECT_SOURCE_DIR}/src/deck/model)
arcana_add_test(spec_anchor_test LIBS arcana::arcana)
arcana_add_test(spec_citation_test)

arcana_write_layers(${CMAKE_CURRENT_BINARY_DIR}/layers.txt)
arcana_add_test(layers_test DEFINES LAYERS_FILE="${CMAKE_CURRENT_BINARY_DIR}/layers.txt")

arcana_add_test(library_test LIBS arcana::arcana
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/loader)

# Consumer tests: build against an installed libarcana
if(ARCANA_INSTALL)
    include(${CMAKE_CURRENT_SOURCE_DIR}/install-tests.cmake)
endif()
