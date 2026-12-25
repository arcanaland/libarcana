# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    palette
    HEADERS histogram.hpp kmeans.hpp oklab.hpp
    SOURCES histogram.cpp kmeans.cpp oklab.cpp
)

arcana_link_internal(arcana-palette PUBLIC arcana-color)
