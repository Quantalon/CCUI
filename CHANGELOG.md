# Changelog

All notable changes to CCUI are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
semantic versioning.

## [0.1.0] - 2026-11-10

### Added

- Header-only C++17 wrapper for CUI, namespace `ccui`:
  - `ContextRef`, `Context`, `Scope`, `Frame`, `zstring`, `state<T>`;
  - `App`, `run`, `App::file_dialog`, `App::open_url`;
  - `SwRenderer`, `GlRenderer`, `Texture`, `DrawDataView`, `draw_data`.
- Widget wrappers for layout, text, controls, navigation, overlays, feedback, data,
  activity and AI/conversation components.
- Call-site helpers: `viewport_size`, `time`, `key_pressed`, `shortcut`,
  `wants_keyboard`, `request_redraw`, theme and accent access, `clip`, `textf`,
  `table_cell_textf`.
- Top-level CMake project: `ccui::ccui` interface target, install rules, exported
  `ccuiConfig.cmake` package and `ccui.pc` pkg-config file.
- `tests/ccui_test.cpp`: ownership, scopes, strings, state, textures and byte-identical
  parity with the raw C API, registered with CTest.
- Ten C++ examples ported from `CUI/examples`.
- `docs/ccui.md` guide and `vibe/ccui-plan.md` design plan.
