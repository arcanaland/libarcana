# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

from __future__ import annotations

from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from ._core import error_code


class deck_error(RuntimeError):
    """A libarcana call failed; ``code`` says how and ``message`` says why."""

    code: error_code
    message: str
