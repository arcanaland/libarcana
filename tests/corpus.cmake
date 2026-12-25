# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

include(FetchContent)

# ----- Reference Decks -------------

option(ARCANA_FETCH_REFERENCE_DECKS "Download reference tarot decks from GitHub" ON)

set(ARCANA_REFERENCE_DECKS_TAG
    57ebc467cf4571a30935e839082c4f2fd268a19b CACHE STRING
    "Commit of arcanaland/reference-decks to test against")

set(ARCANA_REFERENCE_DECKS_DIR "" CACHE PATH
    "Override to use a local reference-decks checkout")

# ----- Commentaries -------------

option(ARCANA_FETCH_ESOTERICA_COMMENTARIES "Download esoterica commentaries from GitHub" ON)

set(ARCANA_ESOTERICA_COMMENTARIES_TAG
    f96de7f295e94eb81d20a713e0cea874eae027b7 CACHE STRING
    "Commit of arcanaland/esoterica to test against")

set(ARCANA_ESOTERICA_COMMENTARIES_DIR "" CACHE PATH
    "Override to use a local esoterica checkout")


# ----- Specifications -------------

option(ARCANA_FETCH_SPECIFICATION "Download the specification text" ON)

set(ARCANA_SPECIFICATION_V1_TAG
    5396d0acb378a7d4b7fe139b4918c1f0f5627198 CACHE STRING
    "Commit of published v1 spec at arcanaland/specifications")

set(ARCANA_SPECIFICATION_V2_TAG
    89403cbcda43d9b13f524399809e7dd938685b61 CACHE STRING
    "Commit of published v2 spec at arcanaland/specifications")

set(ARCANA_SPECIFICATION_ESOTERICA_TAG
    4de1294a5bed2a43c4672b0b5433a4ce8ce43250 CACHE STRING
    "Commit of the esoterica spec at arcanaland/specifications")

set(ARCANA_SPECIFICATION_DIR "" CACHE PATH
    "Override to use a local specification checkout")


# arcana_declare_corpus(<name> REPO <url> TAG <commit> OUT_DIR <var>
#                       [LOCAL <dir>] [ENABLED <bool>])
#
# Sets <var> in the caller's scope to a directory holding the corpus: LOCAL if
# given, the fetched tree if ENABLED, and empty otherwise.
function(arcana_declare_corpus name)
    cmake_parse_arguments(ARG "" "REPO;TAG;OUT_DIR;LOCAL;ENABLED" "" ${ARGN})

    if(ARG_LOCAL)
        set(${ARG_OUT_DIR} ${ARG_LOCAL} PARENT_SCOPE)
        return()
    endif()

    if(NOT ARG_ENABLED)
        set(${ARG_OUT_DIR} "" PARENT_SCOPE)
        return()
    endif()

    FetchContent_Declare(${name}
        GIT_REPOSITORY ${ARG_REPO}
        GIT_TAG ${ARG_TAG}
        # A shallow clone cannot resolve a bare commit
        GIT_SHALLOW FALSE
        SOURCE_SUBDIR no-cmake-here)
    FetchContent_MakeAvailable(${name})

    string(TOLOWER ${name} lower)
    set(${ARG_OUT_DIR} ${${lower}_SOURCE_DIR} PARENT_SCOPE)
endfunction()

set(arcana_fixtures_dir ${CMAKE_CURRENT_SOURCE_DIR}/fixtures)
set(arcana_support_dir ${CMAKE_CURRENT_SOURCE_DIR}/support)


arcana_declare_corpus(reference_decks
    REPO https://github.com/arcanaland/reference-decks.git
    TAG ${ARCANA_REFERENCE_DECKS_TAG}
    LOCAL ${ARCANA_REFERENCE_DECKS_DIR}
    ENABLED ${ARCANA_FETCH_REFERENCE_DECKS}
    OUT_DIR arcana_reference_decks_dir)

arcana_declare_corpus(esoterica_commentaries
    REPO https://github.com/arcanaland/esoterica.git
    TAG ${ARCANA_ESOTERICA_COMMENTARIES_TAG}
    LOCAL ${ARCANA_ESOTERICA_COMMENTARIES_DIR}
    ENABLED ${ARCANA_FETCH_ESOTERICA_COMMENTARIES}
    OUT_DIR arcana_esoterica_commentaries_dir)


arcana_declare_corpus(specification_v1
    REPO https://github.com/arcanaland/specifications.git
    TAG ${ARCANA_SPECIFICATION_V1_TAG}
    LOCAL ${ARCANA_SPECIFICATION_DIR}
    ENABLED ${ARCANA_FETCH_SPECIFICATION}
    OUT_DIR arcana_specification_v1_dir)

arcana_declare_corpus(specification_v2
    REPO https://github.com/arcanaland/specifications.git
    TAG ${ARCANA_SPECIFICATION_V2_TAG}
    LOCAL ${ARCANA_SPECIFICATION_DIR}
    ENABLED ${ARCANA_FETCH_SPECIFICATION}
    OUT_DIR arcana_specification_v2_dir)

arcana_declare_corpus(specification_esoterica
    REPO https://github.com/arcanaland/specifications.git
    TAG ${ARCANA_SPECIFICATION_ESOTERICA_TAG}
    LOCAL ${ARCANA_SPECIFICATION_DIR}
    ENABLED ${ARCANA_FETCH_SPECIFICATION}
    OUT_DIR arcana_specification_esoterica_dir)

set(arcana_specification_v1_file "")
if(arcana_specification_v1_dir)
    set(arcana_specification_v1_file ${arcana_specification_v1_dir}/DECK.md)
endif()

set(arcana_specification_v2_file "")
if(arcana_specification_v2_dir)
    set(arcana_specification_v2_file ${arcana_specification_v2_dir}/DECK.md)
endif()

set(arcana_specification_esoterica_file "")
if(arcana_specification_esoterica_dir)
    set(arcana_specification_esoterica_file ${arcana_specification_esoterica_dir}/ESOTERICA.md)
endif()

# arcana_specification_label(<dir> <var>)
#
# Sets <var> to the `deck/*` tag naming <dir>'s HEAD, minus the prefix, or empty
# where none does.
function(arcana_specification_label dir out)
    set(label "")
    if(dir)
        execute_process(
            COMMAND git -C ${dir} describe --tags --exact-match --match "deck/*" HEAD
            OUTPUT_VARIABLE tag
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            RESULT_VARIABLE failed)
        if(NOT failed)
            string(REGEX REPLACE "^deck/" "" label "${tag}")
        endif()
    endif()
    set(${out} "${label}" PARENT_SCOPE)
endfunction()

arcana_specification_label("${arcana_specification_v1_dir}" arcana_specification_v1_label)
arcana_specification_label("${arcana_specification_v2_dir}" arcana_specification_v2_label)

add_library(arcana-test-corpus INTERFACE)
add_library(arcana::test-corpus ALIAS arcana-test-corpus)

target_include_directories(arcana-test-corpus INTERFACE ${arcana_support_dir})

target_compile_definitions(arcana-test-corpus INTERFACE
    SOURCE_ROOT="${PROJECT_SOURCE_DIR}"
    FIXTURES_DIR="${arcana_fixtures_dir}"
    REFERENCE_DECKS_DIR="${arcana_reference_decks_dir}"
    ESOTERICA_COMMENTARIES_DIR="${arcana_esoterica_commentaries_dir}"
    SPECIFICATION_V1_FILE="${arcana_specification_v1_file}"
    SPECIFICATION_V2_FILE="${arcana_specification_v2_file}"
    SPECIFICATION_ESOTERICA_FILE="${arcana_specification_esoterica_file}"
    SPECIFICATION_V1_TAG="${ARCANA_SPECIFICATION_V1_TAG}"
    SPECIFICATION_V2_TAG="${ARCANA_SPECIFICATION_V2_TAG}"
    SPECIFICATION_ESOTERICA_TAG="${ARCANA_SPECIFICATION_ESOTERICA_TAG}"
    SPECIFICATION_V1_LABEL="${arcana_specification_v1_label}"
    SPECIFICATION_V2_LABEL="${arcana_specification_v2_label}")
