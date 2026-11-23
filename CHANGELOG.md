# Changelog

All notable changes to CCUI are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
semantic versioning. CCUI carries CUI's version numbers: CCUI 1.4.0 wraps
CUI 1.4.0.

## [Unreleased]

## [1.4.0] - 2026-11-23

### Added

- `<ccui/components.hpp>`: the CUI 1.4 instruments, `ccui::dot_chart`,
  `ccui::event_track`, `ccui::readout` and `ccui::dot_display`, with the
  `DotSeries`, `ChartAnnotation`, `DotChartOptions`, `DotChartResult`,
  `EventTrackOptions`, `EventTrackResult`, `ReadoutOptions` and
  `DotDisplayOptions` aliases. `ChartAnnotation` and `CUI_AXIS_HOURS` reach the
  annotations and the time-of-day axis the line and bar charts gained in
  `ChartOptions`.
- `examples/caffeine.cpp`, the port of `CUI/examples/caffeine.c`: a dot-matrix
  chart with annotations, an event track under it, readouts and a dot-matrix
  verdict. It is the twelfth example and the `ccui_caffeine` target.
- The gallery's Instruments page (the 27th page, in `examples/gallery_more.cpp`),
  page for page with `CUI/examples/gallery_more.c`: readouts, the caffeine dot
  chart with its event track, and the dot-matrix display.
- `tests/ccui_test.cpp`: an instruments scene built through the raw C API and
  through CCUI, rendered with two software renderers and compared byte for byte.
- `<ccui/components.hpp>`: wrappers for the larger component families the
  gallery exercises, namely charts and visualization, data grid and filter bar,
  code and JSON, conversation and media, planning, motion and desktop pieces,
  audio, files and the terminal, capture, disclosure and the developer tools,
  with option-struct aliases and scoped guards for the begin/end pairs whose end
  function returns a value.
- `ccui::delta_time`, `ccui::last_id`, `ccui::last_rect`, `ccui::color_of`,
  the leaf overload of `ccui::tree`, and `popover_open`, `popover_close`,
  `popover_toggle`, `popover_is_open`.
- The component gallery port: `examples/gallery.cpp` with `gallery_ui.cpp` and
  `gallery_more.cpp`, mirroring `CUI/examples/gallery.c`, `gallery_ui.c` and
  `gallery_more.c` page for page.
- `tests/gallery_smoke.cpp`, registered with CTest: builds every gallery page
  headlessly in the wide and the narrow layout.

### Changed

- The version is 1.4.0: the `project()` version in `CMakeLists.txt`, the
  `CCUI_VERSION_*` macros in `core.hpp`, `ccui.pc` and the exported
  `ccuiConfigVersion.cmake` all agree, and CCUI now follows CUI's releases
  instead of carrying its own 0.x line.
- CCUI requires CUI 1.4 or newer. `core.hpp` stops the build on an older CUI
  header with a clear message, `find_package(cui 1.4 CONFIG)` /
  `find_dependency(cui 1.4 CONFIG)` say the same to CMake, and `ccui.pc`
  requires `cui >= 1.4`.
- The gallery is 27 pages; `readme.md`, `docs/ccui.md`, `vibe/ccui-plan.md` and
  the CTest description say so.
- `docs/ccui.md` documents the instruments, `CUI_AXIS_HOURS`, the
  `cui_app_desc.app_id` field and the `cui_app_*` functions that take `NULL` for
  the running app.
- `examples/CMakeLists.txt` accepts extra sources, so an example can mirror a
  multi-file C original.
- `readme.md`, `docs/ccui.md` and `vibe/ccui-plan.md` document the components
  header and the gallery; the plan's gallery follow-up is checked off.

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
