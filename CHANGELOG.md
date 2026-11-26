# Changelog

All notable changes to CCUI are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
semantic versioning. CCUI carries CUI's version numbers: CCUI 1.5.0 wraps
CUI 1.5.0.

## [Unreleased]

## [1.5.0] - 2026-11-26

### Added

- `<ccui/ccui.hpp>`: the CUI 1.5 components, `ccui::veil` (a dither cover for a
  picture, a secret or a spoiler, with the reveal flag by reference and an
  optional "changed this frame" out-parameter), `ccui::skeleton_group` (one
  shine, or one band of dots, over every placeholder inside),
  `ccui::status_spinner` and `ccui::spinner` with `SpinnerOptions`, whose
  `SpinnerStyle` reaches CUI 1.5's fifteen spinner styles; `spinner(ui, size)`
  still draws the plain ring.
- `<ccui/ccui.hpp>` frame helpers for CUI 1.5: `request_wakeup`, `set_cursor`,
  `get_cursor`, `set_clipboard_text`, `get_clipboard_text`, `scroll_reveal`,
  `frame_alloc` (with a typed `frame_alloc<T>`), `frame_strdup`, `touch_count`,
  `touch_down`, `touch_pressed`, `touch_released`, `touch_pos`,
  `input_touch`, `input_touch_move`, `input_touch_cancel`,
  `key_action_down`, `input_repeated`, `focus_scope` (by `cui_id` or by name),
  `request_component_focus`, `component_has_input`, `focused_id`,
  `focus_visible`, `window_focused`, `set_input_hook` and `dispatch_input` with
  the `InputEvent`, `InputEventKind`, `InputHook` and `InputRoute` aliases.
- `<ccui/components.hpp>`: `ccui::pattern_meter` with `MeterPart` and
  `PatternMeterOptions` for the dotted usage bar; `ccui::toolbar`,
  `toolbar_group`, `toolbar_button`, `toolbar_separator`, `toolbar_spacer`,
  `toolbar_radio`, `toolbar_primary`, `toolbar_cycle` and `flyout_mark` with
  `ToolbarOptions`, `ToolOptions` and `ToolbarRadioOptions`, so the grouped and
  floating toolbar styles, the inset radio set, the primary action, the cycle
  pickers, the tones and the flyout mark are reachable.
- `<ccui/components.hpp>`: the creative controls, `ccui::status_tag`,
  `ccui::ratio_slider`, `ccui::gradient_slider`, `ccui::step_slider`,
  `ccui::palette_strip`, `ccui::aspect_picker`, `ccui::option_action` and
  `ccui::seed_field`, with their option structs, the `Aspect` and `TagStatus`
  aliases and the `CUI_WELL_*` result flags.
- `<ccui/components.hpp>`: the canvas and bars family, `ccui::format_bar`,
  `ccui::live_cursors`, `ccui::presence_pill`, `ccui::selection_ring`,
  `ccui::canvas_controls`, `ccui::result_card` and `ccui::selection_bar`, with
  `TextFormat`, `TextStyle`, `LiveUser`, `CanvasToggle`, `SelectionAction`,
  `NodeView` and their options.
- `<ccui/components.hpp>`: the voice family, `ccui::voice_wave`,
  `ccui::voice_resample`, `ccui::voice_note` and `ccui::voice_session` with
  `VoiceWaveOptions`, `VoiceNote`, `VoiceNoteOptions`, `VoiceSessionOptions`,
  `VoiceOwner` and `CUI_VOICE_SILENT`. `voice_orb` is documented as deprecated
  in favor of them.
- `<ccui/components.hpp>`: the tree table, `ccui::tree_table` (a
  `TreeTableScope` whose `end()` returns `TreeTableEvents`), `tree_table_row`,
  `tree_table_name`, `tree_table_depth`, `tree_table_menu`, `tree_sort` and
  `tree_move`, so CUI 1.5's drag and drop, context menu and relinking are usable
  from C++.
- `<ccui/components.hpp>`: `ccui::canvas` with `CanvasOptions` (focusable and
  component input), `ccui::wheel_region` and `ccui::wheel_take` for a canvas
  that takes the wheel, `ccui::trace_span_rect` and the `TraceLink` alias for
  the trace viewer's dependency curves.
- `<ccui/render.hpp>`: `ccui::Texture::update`, the `cui_image_update` region
  write for live video, camera previews and dynamic bitmaps, and
  `ccui::GpuRenderer` for the Direct3D 12, Vulkan and Metal renderers, present
  only in builds that turn one on (`CCUI_HAS_GPU_RENDERER`).
- `<ccui/app.hpp>`: `App::maximize`, `minimize`, `restore`, `window_state`,
  `set_position`, `placement`, `follow_system_theme`, `set_title`, `set_size`,
  `size`, `is_software`, `backend` and `native_window`, with the
  `WindowPlacement` and `WindowState` aliases, so a window reopens where it was
  closed and a Light / Dark / System switcher can follow the OS.
- The gallery's *Creative controls* page (the 28th), *Canvas and bars* (29th)
  and *Voice* (30th), page for page with `CUI/examples/gallery_more.c`, and the
  tree table with its drop targets and context menu on the *Files* page.
- `tests/ccui_test.cpp`: a dither scene (dither progress, the pattern meter,
  comic and radar spinners, a skeleton group, the status spinner and a dither
  area chart) built through the raw C API and through CCUI and compared byte for
  byte, and a build of every wrapper CUI 1.5 added, including the tree table
  guard and drop relinking and the canvas wheel helpers.

### Changed

- The version is 1.5.0: `project()` in `CMakeLists.txt`, the `CCUI_VERSION_*`
  macros in `core.hpp`, `ccui.pc` and the exported `ccuiConfigVersion.cmake` all
  agree.
- CCUI requires CUI 1.5 or newer. `core.hpp` stops the build on an older header
  with a clear message, `find_package(cui 1.5 CONFIG)` /
  `find_dependency(cui 1.5 CONFIG)` say the same to CMake, and `ccui.pc`
  requires `cui >= 1.5`.
- The gallery is 30 pages. Its Feedback page shows the dither progress bars,
  the dotted skeleton group, the dither spinners and the status spinner, its
  Charts page the dither area chart and the pattern meter, its Planning page a
  Gantt chart colored by state, its More charts page the new gauge styles and
  band names, its Disclosure page the veil, and its AI page drops the retired
  voice orb for the new Voice page. The profile dialog is draggable and
  resizable.
- `docs/ccui.md`, `readme.md` and `vibe/ccui-plan.md` document the new
  wrappers, the tree table, the app window calls, the GPU renderer and the
  30-page gallery.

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
