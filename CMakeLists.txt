# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 4.3)
project(
    arcana
    VERSION 0.6.0 # expect ABI breaking changes before 1.0
    LANGUAGES CXX
    COMPAT_VERSION 0.6.0
    SPDX_LICENSE "MIT"
  )

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(ARCANA_BUILD_TESTS "Build the arcana test suite" ${PROJECT_IS_TOP_LEVEL})
option(ARCANA_INSTALL "Generate arcana install rules" ${PROJECT_IS_TOP_LEVEL})
option(ARCANA_BUILD_PYTHON "Build the Python binding" OFF)
option(ARCANA_BUILD_BENCH "Build the benchmark harness" ${PROJECT_IS_TOP_LEVEL})
option(ARCANA_FUZZ "Build the libFuzzer executables (needs Clang)" OFF)

set(ARCANA_SANITIZE "" CACHE STRING
    "Sanitizers to build everything with, e.g. address,undefined")

if(ARCANA_SANITIZE)
    add_compile_options(
        -fsanitize=${ARCANA_SANITIZE}
        -fno-sanitize-recover=all
        -fno-omit-frame-pointer
      )
    add_link_options(-fsanitize=${ARCANA_SANITIZE})
endif()

set(ARCANA_TOMLPLUSPLUS_VERSION 3.5.2 CACHE STRING
    "Version of marzer/tomlplusplus to fetch when none as new is installed")

include(FetchContent)

# Not from conan, whose newest is 3.4.0: that has undefined behavior on
# malformed input
FetchContent_Declare(tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v${ARCANA_TOMLPLUSPLUS_VERSION}
    GIT_SHALLOW TRUE
    SYSTEM
    FIND_PACKAGE_ARGS ${ARCANA_TOMLPLUSPLUS_VERSION})
FetchContent_MakeAvailable(tomlplusplus)

if(tomlplusplus_SOURCE_DIR)
    message(STATUS "arcana: tomlplusplus fetched at v${ARCANA_TOMLPLUSPLUS_VERSION}")
else()
    message(STATUS "arcana: tomlplusplus resolved by find_package")
endif()

include(${PROJECT_SOURCE_DIR}/cmake/internal-library.cmake)

add_subdirectory(src)

if(ARCANA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(ARCANA_BUILD_TESTS OR ARCANA_FUZZ)
    add_subdirectory(fuzz)
endif()

if(ARCANA_BUILD_BENCH)
    add_subdirectory(bench)
endif()

if(ARCANA_BUILD_PYTHON)
    add_subdirectory(python)
endif()

if(ARCANA_INSTALL)
    include(${PROJECT_SOURCE_DIR}/cmake/install-rules.cmake)
endif()
