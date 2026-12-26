# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_test(ansi_test LIBS arcana::arcana)
arcana_add_test(backs_test LIBS arcana::arcana)
arcana_add_test(cards_test LIBS arcana::arcana)
arcana_add_test(deck_fields_test LIBS arcana::arcana INCLUDES ${PROJECT_SOURCE_DIR}/tests/loader)
# Links the engine alone: it must not need a deck
arcana_add_test(engine_test LIBS arcana::validation)
arcana_add_test(facts_test LIBS arcana::deck-validation-core arcana::arcana)
arcana_add_test(ids_test LIBS arcana::arcana)
arcana_add_test(images_test LIBS arcana::arcana)
arcana_add_test(surrogate_test LIBS arcana::arcana)
