# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# The layers under src/, and which layers each may use. A target's layer is the
# first directory below src/. A public header's is that of the target owning it.
set(ARCANA_LAYERS base deck esoterica validation)

set(ARCANA_LAYER_base_USES base)
set(ARCANA_LAYER_deck_USES base deck)
set(ARCANA_LAYER_esoterica_USES base esoterica)
set(ARCANA_LAYER_validation_USES base deck validation)

# arcana_current_layer(<var>)
#
# Sets <var> to the layer of the directory being processed.
function(arcana_current_layer out)
    cmake_path(RELATIVE_PATH CMAKE_CURRENT_SOURCE_DIR
        BASE_DIRECTORY ${PROJECT_SOURCE_DIR}/src OUTPUT_VARIABLE path)
    string(REGEX REPLACE "/.*" "" layer "${path}")

    if(NOT layer IN_LIST ARCANA_LAYERS)
        message(FATAL_ERROR
            "${CMAKE_CURRENT_SOURCE_DIR} is in no layer; see cmake/layers.cmake")
    endif()

    set(${out} ${layer} PARENT_SCOPE)
endfunction()

# arcana_check_layer_edge(<target> <lib>)
#
# Stops if <target>'s layer may not use <lib>'s. A target with no layer, such as
# arcana itself, may use anything.
function(arcana_check_layer_edge target lib)
    get_target_property(from ${target} ARCANA_LAYER)
    if(NOT from)
        return()
    endif()

    if(NOT TARGET ${lib})
        message(FATAL_ERROR "${target} links ${lib}, which is not declared yet")
    endif()

    get_target_property(to ${lib} ARCANA_LAYER)
    if(NOT to IN_LIST ARCANA_LAYER_${from}_USES)
        message(FATAL_ERROR
            "${target} (${from}) may not link ${lib} (${to}); see cmake/layers.cmake")
    endif()
endfunction()

# arcana_record_public_headers(<layer> <header>...)
#
# Remembers which layer owns each public header among <header>...
function(arcana_record_public_headers layer)
    foreach(header IN LISTS ARGN)
        foreach(root IN ITEMS ${PROJECT_SOURCE_DIR}/include
                              ${PROJECT_BINARY_DIR}/generated/include)
            cmake_path(IS_PREFIX root "${header}" NORMALIZE is_public)
            if(is_public)
                cmake_path(RELATIVE_PATH header BASE_DIRECTORY ${root} OUTPUT_VARIABLE name)
                set_property(GLOBAL APPEND PROPERTY ARCANA_PUBLIC_HEADERS "header ${layer} ${name}")
            endif()
        endforeach()
    endforeach()
endfunction()

# arcana_write_layers(<file>)
#
# Writes the table for the include test: "uses <layer> <layer>" and
# "header <layer> <name>", one per line.
function(arcana_write_layers file)
    get_property(lines GLOBAL PROPERTY ARCANA_PUBLIC_HEADERS)
    foreach(layer IN LISTS ARCANA_LAYERS)
        foreach(used IN LISTS ARCANA_LAYER_${layer}_USES)
            list(APPEND lines "uses ${layer} ${used}")
        endforeach()
    endforeach()

    list(JOIN lines "\n" text)
    file(CONFIGURE OUTPUT ${file} CONTENT "${text}\n" @ONLY)
endfunction()
