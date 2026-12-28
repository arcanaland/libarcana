# Changelog

Releases of `libarcana`, published to PyPI as `arcana-tarot`.

<!--
## [X.Y.Z] - YYYY-MM-DD

Release description

### Changed

### Added

### Fixed
-->

## [0.6.2] - 2026-12-28

### Added

- New function `seat_card` which swaps majors between Rider-Waite-Smith, Marseille and Thoth.

## [0.6.1] - 2026-12-26

### Added

- New `arcana_tarot.esoterica` module which reads a esoterica files with `load_commentary`.
- Added new property `rule.applies_to` to determine which spec versions a validation rule applies to.
- New `error_code.unsupported_version`.
- New `specification` enum that should be passed to various functions.

### Changed

- **Breaking:** `card_id` and `card_reference` are now read-only.
- The tarot deck component now targets spec v2.0 RC2.

### Fixed

- A name template no-longer allows for mismatching languages.
- Fixed potential crashes with malformed TOML files.

## [0.6.0] - 2026-12-21

### Added

- Support for Windows + an x64 wheel.
- New function `is_custom_name`.
- New class `card_reference`  (card id + optional variant suffix)
- New functions `write_card_image` and `write_card_back_image`.
- New `card_back_design.images`, with `best_raster_for_height`, `best_ansi_for_lines` and `scalable_image`.
- New validation check `missing-required-field`.

### Changed

- `deck_library_path()` follows the deck spec's platform conventions: `~/Library/Application Support/tarot/decks` on macOS and `%LOCALAPPDATA%\tarot\decks` on Windows.

### Fixed

- Fix crash when reading from paths with non-UTF-8 characters.
- Card IDs now correctly refuse to parse reserved custom keys.
- A canonical suit can now add extra ranks (e.g., `minor_arcana.cups.khan`).


## [0.5.2] - 2026-12-06

- Support for reading, creating and writing surrogate files.

### Changed

- The v2 pin is now v2.0-rc.2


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
