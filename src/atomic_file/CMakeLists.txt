# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    atomic_file
    HEADERS atomic_file.hpp
    SOURCES atomic_file.cpp
)

arcana_link_internal(arcana-atomic_file PUBLIC arcana-model PRIVATE arcana-text)
