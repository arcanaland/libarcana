# Changelog

Releases of `libarcana`, published to PyPI as `arcana-tarot`.

<!--
## [X.Y.Z] - YYYY-MM-DD

Release description

### Changed

### Added

### Fixed
-->

## [Unreleased]

Support deck spec v2.0-rc.2's surrogate files.

### Added

- Reading a 2.0 deck's `surrogate/` files. Each one is a `card_image` of kind
  `surrogate` whose `surrogate` holds the parsed file, and a card back's is
  `card_back_design.surrogate`.
- `rgb8`, `surrogate_file`, `read_surrogate_file()`, `card.surrogate()` and
  `deck.is_surrogate_deck()`.

### Changed

- The v2 pin is now v2.0-rc.2 at `4398078`, which is untagged, so
  `spec_pins()[1].label` is empty.
- A surrogate file's `palette_snapped` is gone in v2.0-rc.2, replaced by
  `palette_weights`. The rule codes `bad-palette-snapped-color` and
  `palette-snapped-length-mismatch` are replaced by `bad-palette-weight`,
  `palette-weights-length-mismatch` and `palette-weights-sum-too-large`.
- `card-back-not-baseline-format` no longer reports a design whose only assets
  are surrogates.

### Fixed

- A custom suit whose cards exist only as surrogates is no longer reported by
  `undefined-suit-or-rank-table`.

## [0.5.1] - 2026-11-19

### Added

- Added `arcana.spec_pins()` to expose which specifications we support

## [0.5.0] - 2026-11-18

### Added

- Adding Python wheels for macOS

### Changed

- Major arcana cards now have a number in `card.position` rather than `None`.
- Fixed alt text bug for old 1.0 decks.

## [0.4.0] - 2026-11-17

- Add bindings for `validate()`
- Wheels for Linux aarch64.

## [0.3.0] - 2026-11-16

Support deck spec v2.0-rc.1.


## [0.2.0] - 2026-08-20

Initial support for 2.0 decks.

### Changed

- The deck model is the 2.0 model.

### Added

- Reading 2.0 decks (#34), including artwork variants (#36).
- Extended major arcana identifiers (#31).
- A benchmark harness (#38).

## [0.1.0] - 2026-08-15

Internal alpha. The first release on PyPI.
