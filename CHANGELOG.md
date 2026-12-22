# Changelog

## 1.1.0 — 2026-12-22

### Added

- A language selection screen on launch: `1` English, `2` 中文. The chosen
  language applies to every screen, and `4` in the main menu lets you switch it
  again.
- A complete Simplified Chinese translation of the game: menus, combat text,
  skill descriptions, all 38 skills, 21 monsters, 22 potions, 8 events and
  every status and intent name.
- A new `i18n` module (`i18n.h` / `i18n.c`) holding the message catalogue, with
  `i18n_printf` for translated formats and `i18n_text` for names and prose.
- `README.zh-CN.md`, a Chinese translation of the README.
- Nine new tests covering language switching; the suite now has 306 assertions.

### Changed

- The main menu shows the version number.
- The README license section now names the MITNC-1.0 (MIT + NO CLAUDE) license.

## 1.0.0 — 2026-12-22

- First public release: 15-floor map, 38 skills, 21 monsters, 22 potions,
  8 events, 297 assertions.
