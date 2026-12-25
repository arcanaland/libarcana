# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_test(commentary_registry_test LIBS arcana::esoterica-registry arcana::arcana)
arcana_add_test(commentary_test LIBS arcana::arcana)
arcana_add_test(commentary_corpus_test LIBS arcana::arcana)
arcana_add_test(commentary_reader_test LIBS arcana::esoterica-loader arcana::arcana
    INCLUDES ${PROJECT_SOURCE_DIR}/tests/loader)
