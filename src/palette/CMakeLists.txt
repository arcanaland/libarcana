# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    palette
    HEADERS histogram.hpp kmeans.hpp oklab.hpp splitmix64.hpp
    SOURCES histogram.cpp kmeans.cpp oklab.cpp
)

arcana_link_internal(arcana-palette PUBLIC arcana-color)

# Clang contracts to FMA by default, which changes the extracted palette's bits
target_compile_options(arcana-palette PRIVATE -ffp-contract=off)
