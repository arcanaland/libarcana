# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    card_groups
    HEADERS card_groups.hpp
    SOURCES card_groups.cpp
)

arcana_link_internal(arcana-card_groups PUBLIC arcana-card_id PRIVATE arcana-identifiers)
