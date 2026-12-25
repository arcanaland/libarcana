# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

option(ARCANA_INSTALL_PYTHON_MODULE "Install the arcana_tarot Python package" OFF)

# Development.SABIModule is for nanobind's STABLE_ABI
find_package(
    Python 3.12
    REQUIRED
    COMPONENTS Interpreter Development.Module Development.SABIModule
  )

# nanobind ships its CMake in its Python package
execute_process(
    COMMAND ${Python_EXECUTABLE} -m nanobind --cmake_dir
    OUTPUT_STRIP_TRAILING_WHITESPACE
    OUTPUT_VARIABLE arcana_nanobind_cmake_dir
    COMMAND_ERROR_IS_FATAL ANY
  )

find_package(nanobind CONFIG REQUIRED PATHS ${arcana_nanobind_cmake_dir} NO_DEFAULT_PATH)

set(arcana_python_package arcana_tarot)
set(arcana_python_root ${CMAKE_CURRENT_BINARY_DIR}/import-root)
set(arcana_python_package_dir ${arcana_python_root}/${arcana_python_package})
set(arcana_python_sources
    ${arcana_python_package}/__init__.py
    ${arcana_python_package}/_errors.py
    ${arcana_python_package}/esoterica.py
  )

nanobind_add_module(arcana-python NB_STATIC STABLE_ABI arcana_module.cpp esoterica_module.cpp)

set_target_properties(
    arcana-python
    PROPERTIES
        OUTPUT_NAME _core
        LIBRARY_OUTPUT_DIRECTORY ${arcana_python_package_dir}
  )
target_link_libraries(arcana-python PRIVATE arcana::arcana)

# A package of stubs, since _core has a submodule
set(arcana_python_stubs
    ${arcana_python_package_dir}/_core/__init__.pyi
    ${arcana_python_package_dir}/_core/esoterica.pyi
  )

nanobind_add_stub(
    arcana-python-stub
    MODULE ${arcana_python_package}._core
    RECURSIVE
    OUTPUT_PATH ${arcana_python_package_dir}
    OUTPUT ${arcana_python_stubs}
    MARKER_FILE ${arcana_python_package_dir}/py.typed
    PATTERN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/stubgen-patterns.txt
    PYTHON_PATH ${arcana_python_root}
    DEPENDS arcana-python
  )

foreach(source IN LISTS arcana_python_sources)
    cmake_path(GET source FILENAME name)
    configure_file(${source} ${arcana_python_package_dir}/${name} COPYONLY)
endforeach()

if(ARCANA_INSTALL_PYTHON_MODULE)
    install(TARGETS arcana-python LIBRARY DESTINATION ${arcana_python_package})
    install(
        FILES
            ${arcana_python_sources}
            ${arcana_python_package_dir}/py.typed
        DESTINATION ${arcana_python_package}
      )
    install(FILES ${arcana_python_stubs} DESTINATION ${arcana_python_package}/_core)
endif()

if(ARCANA_BUILD_TESTS)
    # Empty unless ARCANA_SANITIZE is set
    nanobind_sanitizer_preload_env(arcana_python_preload arcana-python)

    add_test(
        NAME python_smoke
        COMMAND
            ${CMAKE_COMMAND} -E env
                PYTHONPATH=${arcana_python_root}
                ARCANA_FIXTURES_DIR=${PROJECT_SOURCE_DIR}/tests/fixtures
                ${arcana_python_preload}
            ${Python_EXECUTABLE} -m pytest -q ${CMAKE_CURRENT_SOURCE_DIR}/tests
      )

    # TODO: what's going on here fellas
    # pip installs pytest here, which ty does not search for a system interpreter
    execute_process(
        COMMAND ${Python_EXECUTABLE} -c "import sysconfig; print(sysconfig.get_path('purelib'))"
        OUTPUT_STRIP_TRAILING_WHITESPACE
        OUTPUT_VARIABLE arcana_python_purelib
        COMMAND_ERROR_IS_FATAL ANY
      )

    # Checks the suite against the generated stub
    add_test(
        NAME python_types
        COMMAND
            ${Python_EXECUTABLE} -m ty check
                --python ${Python_EXECUTABLE}
                --extra-search-path ${arcana_python_root}
                --extra-search-path ${arcana_python_purelib}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests
                ${PROJECT_SOURCE_DIR}/tools/check_wheel_import.py
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
      )

    set_tests_properties(python_smoke python_types PROPERTIES LABELS python)
endif()
