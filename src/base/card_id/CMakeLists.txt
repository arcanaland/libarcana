# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    card_id
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include/base
    HEADERS ${PROJECT_SOURCE_DIR}/include/base/arcana/card_id.hpp
    SOURCES card_id.cpp
)

arcana_link_internal(
    arcana-card_id PUBLIC arcana-error PRIVATE arcana-identifiers arcana-text
)
