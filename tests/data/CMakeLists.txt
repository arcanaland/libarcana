# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

arcana_add_test(card_groups_test LIBS arcana::card_groups arcana::arcana)
arcana_add_test(asset_grammar_test LIBS arcana::vocab)
arcana_add_test(identifiers_test LIBS arcana::identifiers)
arcana_add_test(image_signature_test LIBS arcana::imagesig)
arcana_add_test(language_tag_test LIBS arcana::bcp47)
arcana_add_test(seating_test LIBS arcana::seating arcana::arcana)
arcana_add_test(spdx_test LIBS arcana::spdx)
arcana_add_test(tables_test LIBS arcana::bcp47 arcana::spdx)
arcana_add_test(uri_test LIBS arcana::uri)
arcana_add_test(utf8_path_test LIBS arcana::text)
