# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    seating
    HEADERS seating.hpp
    SOURCES seating.cpp
)

arcana_link_internal(arcana-seating PUBLIC arcana-card_id)
