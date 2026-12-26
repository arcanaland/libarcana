# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# What every specification's checks share. The rules and checks themselves belong
# to their specification's layer.
arcana_add_internal_library(
    validation
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/validation ${CMAKE_CURRENT_SOURCE_DIR}
    HEADERS
        ${PROJECT_SOURCE_DIR}/include/validation/arcana/validation.hpp
        check_table.hpp
        finding.hpp
        rule_table.hpp
        spec_pin.hpp
    SOURCES
        finding.cpp
        pins.cpp
)
