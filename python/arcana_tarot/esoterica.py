# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

"""Commentaries on the cards, read from the Arcana Land esoterica spec's files.

Unstable: anything here may change between releases before 1.0.
"""

from ._core.esoterica import (
    artwork_note,
    card_entry,
    commentary,
    commentary_error,
    commentary_metadata,
    commentary_rel,
    commentary_relation,
    commentary_type,
    commentary_work,
    correspondence,
    effective_language,
    entry_content,
    group_entry,
    group_family,
    group_id,
    is_registered_correspondence,
    is_registered_passage,
    load_commentary,
    passage,
    sharing_terms,
    symbol,
    work_relation,
)

__all__ = [
    "artwork_note",
    "card_entry",
    "commentary",
    "commentary_error",
    "commentary_metadata",
    "commentary_rel",
    "commentary_relation",
    "commentary_type",
    "commentary_work",
    "correspondence",
    "effective_language",
    "entry_content",
    "group_entry",
    "group_family",
    "group_id",
    "is_registered_correspondence",
    "is_registered_passage",
    "load_commentary",
    "passage",
    "sharing_terms",
    "symbol",
    "work_relation",
]
