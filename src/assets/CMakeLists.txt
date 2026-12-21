# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_internal_library(
    assets
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include
    HEADERS ${PROJECT_SOURCE_DIR}/include/arcana/assets.hpp
    SOURCES writer.cpp
)

arcana_link_internal(arcana-assets PUBLIC arcana-model)
arcana_link_internal(arcana-assets PRIVATE arcana-atomic_file arcana-text arcana-vocab)
