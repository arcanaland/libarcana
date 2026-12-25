# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

from __future__ import annotations

from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from ._core import error_code


class deck_error(RuntimeError):
    code: error_code
    message: str


class commentary_error(RuntimeError):
    code: error_code
    message: str
