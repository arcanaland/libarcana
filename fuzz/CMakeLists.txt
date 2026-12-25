# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

find_package(Catch2 3 REQUIRED)
include(Catch)

# arcana_add_fuzz_target(<name> [LIBS <l>...])
#
# Declares arcana-fuzz-<name> from targets/<name>.cpp and adds it to
# arcana-fuzz-targets. The function it defines is declared in targets.hpp.
function(arcana_add_fuzz_target name)
    cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})

    add_library(arcana-fuzz-${name} STATIC targets/${name}.cpp)
    target_include_directories(arcana-fuzz-${name} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(arcana-fuzz-${name} PRIVATE arcana::arcana ${ARG_LIBS})

    target_link_libraries(arcana-fuzz-targets INTERFACE arcana-fuzz-${name})
endfunction()

add_library(arcana-fuzz-targets INTERFACE)

arcana_add_fuzz_target(language_tag LIBS arcana::bcp47)
arcana_add_fuzz_target(spdx_expression LIBS arcana::spdx)
arcana_add_fuzz_target(identifiers LIBS arcana::identifiers)
arcana_add_fuzz_target(hex_color)
arcana_add_fuzz_target(image_signature LIBS arcana::imagesig)
arcana_add_fuzz_target(deck)
arcana_add_fuzz_target(surrogate)

# Every committed input, one path per line
file(GLOB inputs CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/inputs/*/seeds/*
    ${CMAKE_CURRENT_SOURCE_DIR}/inputs/*/regressions/*)
list(JOIN inputs "\n" inputs)
file(CONFIGURE OUTPUT inputs.txt CONTENT "@inputs@\n" @ONLY)

arcana_add_test(fuzz_replay_test
    LIBS arcana-fuzz-targets
    DEFINES FUZZ_INPUT_LIST="${CMAKE_CURRENT_BINARY_DIR}/inputs.txt")
