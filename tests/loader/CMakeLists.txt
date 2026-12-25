# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

# dispatch_test, reader_test and corpus_test drive the public load_deck over a deck on disk,
# so arcana::arcana already carries everything they include.
arcana_add_test(dispatch_test LIBS arcana::arcana)
arcana_add_test(reader_test LIBS arcana::arcana)
arcana_add_test(corpus_test LIBS arcana::arcana)
arcana_add_test(surrogate_deck_test LIBS arcana::arcana)

arcana_add_test(loader_test LIBS arcana::loader-v1 arcana::arcana)
# The one true leaf here: OBJECT libraries do not propagate objects, so the
# targets under the loader core are named explicitly rather than arrived at.
arcana_add_test(names_test
    LIBS arcana::loader-core arcana::model arcana::card_id arcana::toml arcana::identifiers)
arcana_add_test(summary_test LIBS arcana::loader arcana::arcana)
