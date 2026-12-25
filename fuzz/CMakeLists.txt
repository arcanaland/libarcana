# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# arcana_add_fuzz_target(<name> [LIBS <l>...])
#
# Declares arcana-fuzz-<name> from targets/<name>.cpp and adds it to
# arcana-fuzz-targets. The function it defines is declared in targets.hpp.
# With ARCANA_FUZZ, also builds the libFuzzer executable fuzz_<name>.
function(arcana_add_fuzz_target name)
    cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})

    add_library(arcana-fuzz-${name} STATIC targets/${name}.cpp)
    target_include_directories(arcana-fuzz-${name} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(arcana-fuzz-${name} PRIVATE arcana::arcana ${ARG_LIBS})

    target_link_libraries(arcana-fuzz-targets INTERFACE arcana-fuzz-${name})

    if(ARCANA_FUZZ)
        configure_file(libfuzzer_main.cpp.in fuzz_${name}.cpp @ONLY)
        add_executable(fuzz_${name} ${CMAKE_CURRENT_BINARY_DIR}/fuzz_${name}.cpp)
        target_link_libraries(fuzz_${name} PRIVATE arcana-fuzz-${name})
        target_link_options(fuzz_${name} PRIVATE -fsanitize=fuzzer)
    endif()
endfunction()

add_library(arcana-fuzz-targets INTERFACE)

arcana_add_fuzz_target(language_tag LIBS arcana::bcp47)
arcana_add_fuzz_target(spdx_expression LIBS arcana::spdx)
arcana_add_fuzz_target(identifiers LIBS arcana::identifiers)
arcana_add_fuzz_target(hex_color)
arcana_add_fuzz_target(image_signature LIBS arcana::imagesig)
arcana_add_fuzz_target(deck)
arcana_add_fuzz_target(surrogate)

if(NOT ARCANA_BUILD_TESTS)
    return()
endif()

find_package(Catch2 3 REQUIRED)
include(Catch)

# Every committed input, one path per line
file(GLOB inputs CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/inputs/*/seeds/*
    ${CMAKE_CURRENT_SOURCE_DIR}/inputs/*/regressions/*)
list(JOIN inputs "\n" inputs)
file(CONFIGURE OUTPUT inputs.txt CONTENT "@inputs@\n" @ONLY)

arcana_add_test(fuzz_replay_test
    LIBS arcana-fuzz-targets
    DEFINES FUZZ_INPUT_LIST="${CMAKE_CURRENT_BINARY_DIR}/inputs.txt")
