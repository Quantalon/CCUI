# CCUI: C++17 wrapper for CUI

CCUI is a header-only C++ wrapper around CUI. It keeps CUI's C ABI and behavior,
and adds the pieces a C++ program expects: RAII, scope guards,
`std::string_view`, `std::optional` and capturing callbacks. Components that are
not wrapped stay available through the C API.

- Namespace: `ccui`
- Headers: `<ccui/ccui.hpp>` (core and widgets), `<ccui/components.hpp>` (the larger
  component families), `<ccui/app.hpp>`, `<ccui/render.hpp>`
- CMake target: `ccui::ccui`
- Language: C++17 or newer
- Version: 1.6.0; CCUI carries CUI's version and needs CUI 1.6 or newer
- Library: still `cui`; CCUI adds no binary

The full design and delivery plan is in [`ccui-plan.md`](../vibe/ccui-plan.md).

## Install

The repository is a CMake project that builds the CUI submodule and the wrapper
together:

```sh
git submodule update --init
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

CCUI builds against the bundled CUI in `CUI/` so the two versions match.
`-DCCUI_BUILD_EXAMPLES=OFF` and `-DCCUI_BUILD_TESTS=OFF` skip those targets.

To install and consume the package:

```sh
cmake --install build --prefix /your/prefix
```

```cmake
find_package(cui 1.6 CONFIG REQUIRED)
find_package(ccui CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ccui::ccui)
```

`ccui::ccui` links `cui::cui`, so it inherits the platform libraries,
`CUI_SHARED` on Windows and the CUI include directory. As a subdirectory of
another project:

```cmake
add_subdirectory(CCUI)
target_link_libraries(my_app PRIVATE ccui::ccui)
```

If you build without CMake, add `include/` to the include path and link CUI as
before:

```cpp
#include <ccui/ccui.hpp>
```

## First window

```cpp
#include <ccui/ccui.hpp>
#include <ccui/app.hpp>

int main() {
    cui_app_desc desc{};
    desc.title = "CCUI";
    desc.width = 480;
    desc.height = 320;

    return ccui::run(desc, [](ccui::ContextRef ui) {
        cui_box page{};
        page.pad = 24;
        page.gap = 12;
        {
            [[maybe_unused]] auto column = ccui::column(ui, page);
            ccui::heading(ui, "Hello, CCUI", 2);
            ccui::text(ui, "A C++17 header-only wrapper.");
            if (ccui::button(ui, "Save")) {
                // handle the click
            }
        }
    });
}
```

`ccui::run` accepts a capturing lambda, unlike `cui_app_run`, and destroys the
window if the callback throws. The callback can also take
`(ccui::App& app, ccui::ContextRef ui)` when it needs the window, for example
`app.quit()`.

`cui_app_desc` reaches CUI unchanged, so the fields CUI adds are available as soon as
they ship. Since CUI 1.4 that includes `app_id`: on Linux, name your `.desktop` file
after it (for example `org.example.Notes.desktop`) and the desktop shows that name and
icon for the window. CUI also lets `cui_app_quit`, `cui_app_set_title` and the other
`cui_app_*` functions take `NULL` for the running app, which is how a `cui_app_run`
callback reaches its window when it is not going through `ccui::run`.

Since CUI 1.5 a window can also be maximized, minimized, restored, moved and reopened
where it was closed. `ccui::App` carries those calls:

```cpp
ccui::WindowPlacement saved{};
if (app.placement(saved)) {            // also while maximized or minimized
    /* write saved.x, saved.y, saved.width, saved.height and saved.state */
}

cui_app_desc desc{};
desc.placement = &saved;               // next run: reopen where it was
desc.placement = nullptr;              // or let the system place it
app.maximize();                        // a window that opens maximized
app.restore();
app.set_position(120, 80);
app.follow_system_theme(true);         // a Light / Dark / System switcher
```

`App::window_state()` reads `CUI_WINDOW_NORMAL`, `CUI_WINDOW_MAXIMIZED`,
`CUI_WINDOW_MINIMIZED` or `CUI_WINDOW_FULLSCREEN`; on X11 the window manager
carries a request out a few frames later. Nothing happens where the window manager
or the platform cannot do it (a fixed-size window, Wayland placement).

CUI 1.6 adds fullscreen, window backdrops, runtime title-bar switching, close
interception, waking from a worker and live resizing. `ccui::App` forwards them:

```cpp
ccui::App app(desc, CUI_BACKDROP_WINDOW, 0);   // or ccui::run_with_backdrop(desc, role, opacity, frame)
if (app.backdrop() == CUI_BACKDROP_WINDOW) { /* the platform applied it */ }
app.set_backdrop(CUI_BACKDROP_SIDEBAR);        // true when applied immediately
app.set_backdrop_opacity(191);                 // for CUI_BACKDROP_TRANSLUCENT only

if (ccui::key_pressed(ui, CUI_KEY_F11)) {
    if (app.window_state() == CUI_WINDOW_FULLSCREEN) app.restore();
    else app.fullscreen();
}

app.set_intercept_close(true);                 // ask before losing unsaved work
if (app.close_requested()) { /* show a dialog; app.quit() closes it */ }
app.set_sw_threads(1);                         // software renderer: one thread
if (app.set_custom_title_bar(true)) {          // draw ccui::title_bar instead of the system caption
    /* the window is now the app-drawn one; check app.custom_title_bar() each frame */
}
```

`cui_app_desc` still reaches CUI unchanged, so CUI 1.6's `custom_title_bar`,
`load_system_cjk` and `fullscreen` fields are set on the raw description. A
worker thread with the app pointer can call `app.wake()` after publishing its
result; join the worker before the app is destroyed. The loop form opts into
smooth live resizing with `app.set_live_frame(frame, user)`, where the frame is
an ordinary `void (*)(cui_ctx*, void*)`; pass the function the loop builds its
components with. `ccui::run` drives the loop itself and does not install that
callback, so while the modal resize loop holds the window the last frame is
re-presented; use the loop form when live resizing matters. `app.native_display()`
returns the X11 `Display*` or Wayland `wl_display*` behind `native_window()`, or
`nullptr` elsewhere.

For your own window, renderer and frame loop, use `Context`, `Frame` and the
renderer wrappers:

```cpp
#include <ccui/ccui.hpp>
#include <ccui/render.hpp>

ccui::SwRenderer renderer;
cui_ctx_desc desc{};
desc.renderer = renderer.iface();
ccui::Context ui(desc);

cui_set_viewport(ui.get(), 800, 600, 1.0f);

for (int frame = 0; frame < 3; ++frame) {
    [[maybe_unused]] ccui::Frame current(ui, 1.0f / 60.0f);
    {
        [[maybe_unused]] auto column = ccui::column(ui);
        ccui::text(ui, "Headless frame");
    }
}
```

## Examples

`examples/` contains the CUI examples written again in C++ with CCUI. Each file
keeps the layout, state and behavior of its C counterpart in `CUI/examples/`:

`hello` (the smallest app), `todo` (owning state, list, dialog, file saving),
`settings` (forms, theme and accent), `notes` (split view, context menus, native
file dialog), `mail` (three panes, painted rows, shortcuts), `tracker` (painted
glyphs, sheets, timeline), `music` (painted cover art, transport bar),
`finance` (painted card, charts), `dashboard` (sidebar, KPIs, charts, table),
`assistant` (chat, reasoning, tool calls, sources), `caffeine` (dot-matrix chart
with annotations, event track, readouts and a dot-matrix display), `titlebar`
(an app-drawn title bar with a sidebar segment and controls), `mindmap` (*Grove*,
a mind map on the board with notes, checklists, pictures, video links and an
editor panel), `backdrop` (window materials, blur, translucency and switching
captions at runtime) and `gallery` (30 pages that cover most of CUI: actions,
inputs, pickers, capture, disclosure,
data grid, code, media, planning, charts, instruments, creative controls, the
canvas and bars family, voice, motion, AI, audio, files and developer tools).

The gallery keeps the three-file layout of its C original: `gallery.cpp` (the
window), `gallery_ui.cpp` (the core component pages, sidebar and overlays) and
`gallery_more.cpp` (the extended pages). It is built with `CCUI_BUILD_EXAMPLES=ON`
(the default for a standalone build); `tests/gallery_smoke.cpp` builds every page
headlessly in CTest.

## What CCUI owns

| C | CCUI | Rule |
|---|---|---|
| `cui_ctx*` | `ccui::Context` | Move-only owner; null after a move |
| borrowed `cui_ctx*` | `ccui::ContextRef` | Copyable, never destroys |
| `cui_app*` | `ccui::App` | Owns its context; `app.ui()` borrows |
| `cui_sw_renderer*` | `ccui::SwRenderer` | Must outlive the context |
| `cui_gl_renderer*` | `ccui::GlRenderer` | Destroy while the GL context is current |
| `cui_gpu_renderer*` | `ccui::GpuRenderer` | One per platform, in builds with `CUI_D3D12`, `CUI_VULKAN` or `CUI_METAL` |
| `cui_texture` | `ccui::Texture` | Context must outlive the texture |
| `cui_draw_data*` | `ccui::DrawDataView` | Valid from `end_frame` to the next `begin_frame` |

Declare resources before the context that uses them:

```cpp
ccui::SwRenderer renderer;      // destroyed last
ccui::Context ui(desc);         // destroyed first
```

A `Scope`, `Texture` or state object that outlives its `Context` is undefined
behavior, exactly as in C.

## Scopes

CUI has two kinds of `begin`/`end` pairs. CCUI encodes both in `ccui::Scope`.

Always end:

```cpp
{
    [[maybe_unused]] auto column = ccui::column(ui);
    ccui::text(ui, "inside");
}   // cui_box_end() runs here
```

Conditional (only end when `begin` returned true):

```cpp
bool open = true;
{
    auto dialog = ccui::dialog(ui, "Settings", open);
    if (dialog) {
        ccui::text(ui, "The dialog is open.");
    }
}   // cui_dialog_end() runs only when it opened
```

This is safer than the C macros: `return`, `break` and exceptions still run the
destructor. A `Scope` is `[[nodiscard]]`, move-only, and must stay on the stack.

`ccui::card` is special: `cui_card_begin`'s bool means "clicked", not "opened".
The card scope is always active; the click comes back through a `bool*`:

```cpp
bool clicked = false;
{
    [[maybe_unused]] auto card = ccui::card(ui, {}, &clicked);
    ccui::text(ui, "Card body");
}
if (clicked) { /* ... */ }
```

## Strings

Component wrappers take `ccui::zstring`. It accepts all three common forms:

```cpp
ccui::text(ui, "literal");                       // no copy
ccui::text(ui, std::string("std::string"));      // no copy, uses c_str()
ccui::text(ui, std::string_view("view"));        // copied, because a view
                                                  // need not be terminated
```

CUI calls `strlen` on labels and ids, so a raw `std::string_view` is not safe.
`zstring` stores a temporary `std::string` only for the view case; the storage
lives through the call. Do not store a `zstring` beyond the call.

CUI reads component labels and copies node text during the call. Some options
fields (tooltip, icon, placeholder) and the table column array are read while
the component builds, so keep those strings alive for the call/block, not
beyond it. APIs that keep a pointer across frames are not wrapped and still
need stable storage:

- `cui_set_strings`
- `cui_font_load_memory(copy = false)`
- `cui_platform_iface` callbacks

Embedded `'\0'` is unsupported, as in C.

## Exceptions and no-exceptions builds

- `Context`, `App`, `SwRenderer` and `GlRenderer` throw
  `std::runtime_error` on construction failure when exceptions are enabled.
- `try_create()` returns `std::optional`; it does not throw itself, so it is the
  entry point for callers that prefer error codes. A dedicated no-exceptions
  compile check is on the roadmap.
- Destructors and `Scope::close()` are `noexcept`.
- `ccui::run` lets a C++ exception leave the callback after `~App()` has
  destroyed the window. An exception in the middle of a frame leaves that frame
  incomplete; CUI is not exception-safe, so prefer handling errors inside the
  frame.
- Custom renderer or platform callbacks must catch at the C boundary. Do not
  let an exception unwind through a C frame.

`CCUI_HAS_EXCEPTIONS` is `0` or `1` after including CCUI.

## Per-widget state

`cui_state` may realloc its block, so do not place a `std::string` or
`std::vector` in it directly. `ccui::state<T>` stores only a `T*` and registers
the destructor with `cui_state_on_free`:

```cpp
struct counter {
    int value = 0;
};

const cui_id id = ccui::make_id(ui, "counter");
counter& state = ccui::state<counter>(ui, id);
++state.value;
```

`T` must have a non-throwing destructor. State is for per-widget UI state, not
for the app's data model.

## Frame helpers

The per-frame queries and settings that are not components are one-line wraps:

```cpp
const float width = ccui::viewport_size(ui).x;
if (!ccui::wants_keyboard(ui) && ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_K)) open = true;
if (ccui::key_pressed(ui, CUI_KEY_SPACE)) toggle_playback();
ccui::request_redraw(ui);                       // keep an animation running
ccui::request_wakeup(ui, 1.0f / 30.0f);         // an app that sleeps between frames
if (dark) ccui::set_theme(ui, CUI_THEME_DARK);
ccui::theme(ui)->font_scale = 1.1f;             // edit the live theme
```

`ccui::clip(ui, rect)` is a scope that clips child drawing; `ccui::time(ui)` is
the seconds since the context was created.

CUI 1.5's frame helpers are wrapped too:

```cpp
ccui::set_clipboard_text(ui, "a path");         // menu or status bar items
const char* pasted = ccui::get_clipboard_text(ui);
ccui::set_cursor(ui, CUI_CURSOR_HAND);          // the last request in a frame wins
ccui::scroll_reveal(ui, "list", row_id);        // keep a row in view, the least move

if (ccui::touch_count(ui) > 0 && ccui::touch_pressed(ui, 0)) {
    const cui_vec2 at = ccui::touch_pos(ui, 0);
    /* ... */
}
```

CUI 1.6 adds click-on-press, focus by id and a system CJK fallback:

```cpp
ccui::set_click_on_press(ui, true);             // persists for this context; release stays the default
{
    auto scope = ccui::click_on_press_scope(ui, false);   // overrides in either direction
    ccui::button(ui, "Delete");
}
const bool pressing = ccui::is_click_on_press(ui);

if (!ccui::wants_keyboard(ui) && ccui::key_pressed(ui, CUI_KEY_SLASH))
    ccui::focus_id(ui, ccui::make_id(ui, "Search"));      // 0 clears focus
ccui::font_add_system_fallback(ui);             // or set desc.load_system_cjk when creating
```

`ccui::title_bar_hit_test` and the `WindowFrame`, `WindowButton` and `TitleBarHit`
aliases expose CUI 1.6's platform hooks for a window that draws its own title bar.

The frame arena holds temporary data a deferred canvas paint callback reads after
the caller's stack frame is gone, and it is freed at the next `begin_frame`:

```cpp
char* copy = ccui::frame_strdup(ui, some_view);     // a copy in the arena
int* numbers = ccui::frame_alloc<int>(ui, 16);      // 16 zeroed ints
```

Keyboard focus is reachable for a canvas that asked for component input, and a
focus scope restricts Tab to one pane of a workspace:

```cpp
{
    [[maybe_unused]] auto pane = ccui::focus_scope(ui, ccui::make_id(ui, "editor"), true);
    /* widgets here are the tab order; other panes stay clickable */
}
ccui::request_component_focus(ui, canvas_id);
if (ccui::component_has_input(ui, canvas_id)) { /* it may take input now */ }
```

For an app that routes input itself, `ccui::set_input_hook` filters every event
before CUI's handling and `ccui::dispatch_input` sends one captured key, text or
focus event through a route callback first:

```cpp
bool route(cui_ctx*, void* user, const cui_input_event* event) {
    /* return true to consume it */
    return false;
}
ccui::set_input_hook(ui, [](cui_ctx* ctx, const cui_input_event* event, void* user) {
    return route(ctx, user, event);
}, nullptr);
```

## Wrapped components

`<ccui/ccui.hpp>` wraps the components most screens are built from.

Layout and identity:

`box`, `row`, `column`, `card`, `scroll`, `split`, `split_next`, `spacer`,
`gap`, `separator`, `make_id`, `id_scope`, `disabled_scope`, `focus_scope`,
`clip`, `scroll_reveal`.

Frame queries and settings:

`viewport_size`, `time`, `delta_time`, `key_pressed`, `key_down`,
`key_action_down`, `shortcut`, `key_mods`, `wants_keyboard`, `wants_mouse`,
`request_redraw`, `request_wakeup`, `is_disabled`, `last_id`, `last_rect`,
`color_of`, `theme_mode`, `set_theme`, `accent`, `set_accent`, `theme`,
`set_reduced_motion`, `set_cursor`, `get_cursor`, `set_clipboard_text`,
`get_clipboard_text`, `focused_id`, `window_focused`, `focus_visible`,
`request_component_focus`, `component_has_input`, `set_input_hook`,
`dispatch_input`, `input_repeated`, `frame_alloc`, `frame_strdup`, `touch_count`,
`touch_down`, `touch_pressed`, `touch_released`, `touch_pos`, `input_touch`,
`input_touch_move`, `input_touch_cancel`.

Text and actions:

`text`, `textf`, `heading`, `label`, `secondary`, `muted`, `code`, `kbd`,
`link`, `icon`, `button`, `icon_button`, `segmented`.

Selection and input:

`checkbox`, `toggle` (CUI's switch), `radio`, `radio_group`, `slider`,
`range_slider`, `rating`, `chip`, `input`, `textarea`, `search`, `number`,
`select`, `date_picker`, `color_picker`.

Navigation and commands:

`tabs`, `nav_item`, `nav_section`, `breadcrumb`, `pagination`, `stepper`,
`command_palette`.

Overlays and feedback:

`dialog`, `sheet`, `menu`, `context_menu`, `popover`, `popover_open`,
`popover_close`, `popover_toggle`, `popover_is_open`, `accordion`, `tree`,
`veil`, `menu_item`, `menu_separator`, `menu_label`, `tooltip`,
`dialog_footer`, `user_menu`, `toast`, `toast_action_clicked`, `toast_dismiss`,
`alert`, `progress`, `progress_ring`, `spinner`, `status_spinner`, `skeleton`,
`skeleton_group`, `badge`, `avatar`, `avatar_group`, `empty_state`,
`number_roll`, `copy_button`, `timeline_item`.

Data and images:

`list_item`, `table`, `table_row`, `table_cell`, `table_cell_text`,
`table_cell_textf`, `image`.

AI and conversation (CUI's AI components, declared in `<cui/cui.h>`):

`chat_message`, `chat_divider`, `typing_indicator`, `chat_composer`,
`source_list`, `citation`, `context_meter`, `agent_plan`, `agent_status`,
`model_picker`, `prompt_suggestions`, `response_actions`, `reasoning`,
`tool_call`, `typewriter`.

`<ccui/components.hpp>` wraps the rest of the gallery's component set. It
includes `<ccui/widgets.hpp>`, so one include is enough when an app uses both.

- Layout extras: `scroll_to`, `canvas` (with `CanvasOptions`), `wheel_region`,
  `wheel_take`, `virtual_list`, `reorder`, `reorder_item`, `tree_cell`.
- Actions and small components: `metric`, `meter`, `gauge`, `button_group`,
  `hold_button`, `split_button`, `toggle_group`, `confirm_button`,
  `status_button`, `reactions`, `theme_switcher`, `theme_toggle`, `speed_dial`,
  `swipe_item`.
- Selection extras: `radio_cards`, `tag_input`, `otp_input`,
  `password_strength`.
- Smart inputs and pickers: `inline_edit`, `scrub`, `money_input`,
  `shortcut_recorder`, `emoji_picker`, `multi_select`, `date_range_picker`,
  `range_calendar`, `time_picker`, `wheel_picker`, `time_dial`, `ruler_slider`,
  `histogram_slider`.
- Creative controls: `status_tag`, `ratio_slider`, `gradient_slider`,
  `step_slider`, `palette_strip`, `aspect_picker`, `option_action`,
  `seed_field`, with `StatusTagOptions`, `RatioSliderOptions`,
  `GradientSliderOptions`, `StepSliderOptions`, `PaletteStripOptions`,
  `AspectPickerOptions`, `OptionActionOptions`, `SeedFieldOptions`, the `Aspect`
  and `TagStatus` aliases and the `CUI_WELL_CHANGED` / `CUI_WELL_ACTION` flags.
- Toolbar: `toolbar`, `toolbar_group`, `toolbar_button`, `toolbar_separator`,
  `toolbar_spacer`, `toolbar_radio`, `toolbar_primary`, `toolbar_cycle` and
  `flyout_mark`, with `ToolbarOptions` (`CUI_TOOLBAR_PLAIN`, `_GROUPED`,
  `_FLOATING`), `ToolOptions` (the tone and the flyout corner mark) and
  `ToolbarRadioOptions`.
- Canvas and bars: `format_bar`, `live_cursors`, `presence_pill`,
  `selection_ring`, `canvas_controls`, `result_card`, `selection_bar`, with
  `TextFormat`, `TextStyle`, `LiveUser`, `CanvasToggle`, `SelectionAction`, the
  `NodeView` alias and the `CUI_FORMAT_*`, `CUI_CANVAS_*` and
  `CUI_SELECTION_*` flags.
- Voice: `voice_wave`, `voice_resample`, `voice_note`, `voice_session`, with
  `VoiceWaveOptions`, `VoiceNote`, `VoiceNoteOptions`, `VoiceSessionOptions` and
  the `VoiceOwner` alias. `CUI_VOICE_SILENT` is a gap in a voice, and
  `CUI_VOICE_MUTED` a session state. `voice_orb` is deprecated by CUI in favor
  of these.
- Capture: `dropzone`, `dropped_file`, `avatar_upload`, `signature_pad`.
- Disclosure: `banner`, `hover_card`, `confirm_popover`, `expandable_text`,
  `expandable_card`, `countdown`, `checklist`, `toc`, `toc_anchor`.
- Data: `filter_bar`, `data_grid`, `data_grid_row`, `data_grid_cell`,
  `data_grid_cell_text`, `data_grid_cell_edit`, `data_grid_edit`,
  `tree_table` (a `TreeTableScope` whose `end()` returns `TreeTableEvents`),
  `tree_table_row`, `tree_table_name`, `tree_table_depth`, `tree_table_menu`,
  `tree_sort`, `tree_move`, `code_block`, `json_view`.
- Conversation and media: `comment`, `presence`, `counter`, `ticker`,
  `carousel`, `carousel_slide`, `image_viewer`, `cropper`, `image_compare`,
  `card_stack`, `card_stack_item`.
- Planning: `kanban`, `kanban_column`, `kanban_card`, `week_calendar`,
  `month_calendar`, `gantt` (with the `GanttState` alias for
  `cui_gantt_task.state`).
- Charts: `line_chart`, `bar_chart`, `donut_chart`, `sparkline`, `heatmap`,
  `calendar_heatmap`, `treemap`, `radar_chart`, `funnel`, `sankey`, `waffle`,
  `split_bar`, `bar_list`, `activity_rings`, `scatter_chart`, `radial_gauge`
  (with the `GaugeStyle` alias), `candlestick`, `pattern_meter`.
  `ChartOptions` carries CUI 1.5's `dither`, `x_min` and `x_max`, and
  `ChartAnnotation` its per-annotation `color`.
- Instruments: `dot_chart`, `event_track`, `readout`, `dot_display`, with the
  `ChartAnnotation`, `DotSeries`, `DotChartOptions`, `DotChartResult`,
  `EventTrackOptions`, `EventTrackResult`, `ReadoutOptions` and
  `DotDisplayOptions` aliases. Line and bar charts take the same
  `ChartAnnotation` array in `ChartOptions`, and `CUI_AXIS_HOURS` labels an axis
  as times of day. `AxisLabel` (`cui_axis_label_fn`) writes labels a format
  string cannot describe, such as month names.
- Motion and desktop: `shimmer_text`, `text_reveal`, `word_rotate`,
  `gradient_text`, `loader`, `spotlight`, `dock`, `dock_item`,
  `dock_separator`, `control_tile`, `now_playing`, `waveform`, `tab_bar`.
- AI and audio: `voice_orb`, `knob`, `fader`, `level_meter`, `tour`.
- Files: `file_browser`, `file_picker`, `fs_list`, `terminal`,
  `terminal_init`, `terminal_write`, `terminal_printf`, `terminal_clear`.
- Developer tools: `kv_editor`, `problems`, `pipeline`, `query_builder`,
  `query_text`, `schedule_picker`, `keymap`, `commit_graph`, `graph_view`,
  `waterfall`, `trace_view`, `trace_sort`, `trace_span_rect`, `regex_tester`,
  `test_explorer`, `stack_trace`, `request_bar`, `response_status`, `uptime`,
  `time_histogram`, `coverage`, `blame`, `feature_flags`, `api_explorer`, with
  the `TraceLink` alias for `cui_trace_opts.links`.
- Small helpers: `accent_name`, `date_today`, `date_from_days`,
  `date_to_days`, `url_params`, `url_set_params`.

A block whose end function returns a value has a guard: `end()` returns the C
result, and the destructor closes a guard the caller did not end. The grid below
is the whole pattern:

```cpp
#include <ccui/components.hpp>

const ccui::GridColumn columns[2] = {
    {"Name", CUI_FILL, CUI_TEXT_LEFT, true},
    {"Email", CUI_PX(200), CUI_TEXT_LEFT, false},
};

int first = 0, last = 0;
ccui::GridOptions grid{};
grid.height = CUI_PX(420);
if (auto rows = ccui::data_grid(ui, "people", columns, 2, 2000, first, last, &grid)) {
    for (int r = first; r < last; ++r) {
        ccui::data_grid_row(ui, r);
        ccui::data_grid_cell_text(ui, "a cell");
    }
}                                 // cui_data_grid_end runs here

auto reorder = ccui::reorder(ui, "tasks", order, 5);
for (int i = 0; i < 5; ++i) {
    auto item = ccui::reorder_item(ui, i);
    /* row content */
}
if (reorder.end()) save_order();  // true when the user moved a row
```

`data_grid`, `tree_table`, `reorder`, `swipe_item`, `card_stack` and `kanban`
have such a guard. A conditional `Scope`, such as `dialog`, `menu`, `tree`,
`table`, `tree_table_menu` or `veil`, goes in the `if` initializer so that it
closes at the end of the statement, exactly like CUI's `CUI__SCOPE_IF`:

```cpp
if (auto menu = ccui::menu(ui, "Options", options)) {
    ccui::menu_item(ui, "Rename");
}                                 // cui_menu_end runs here
```

Declaring the scope before the `if` would keep it open to the end of the
enclosing block and nest the components that follow.

`tree_table` is the data grid over a node array. Its drag and drop, its context
menu and the relinking are all in the wrapper:

```cpp
ccui::TreeTableOptions opts{};
opts.root = root;
opts.guides = true;
opts.draggable = true;

auto table = ccui::tree_table(ui, "files", columns, 3, nodes, node_count, &opts);
for (int n; (n = ccui::tree_table_row(ui)) >= 0;) {
    ccui::tree_table_name(ui, labels[n], icons[n]);   // the first column
    ccui::data_grid_cell_text(ui, sizes[n]);          // the others
}
const ccui::TreeTableEvents events = table.end();
if (events.drop_count > 0)
    root = ccui::tree_move(nodes, node_count, root, events.dropped, events.drop_count,
                           events.drop_target, events.drop_where);

int menu_node = -1;
if (auto menu = ccui::tree_table_menu(ui, "files", menu_node)) {
    if (ccui::menu_item(ui, "Rename")) rename(menu_node);
}                                 // cui_tree_table_menu_end runs here
```

The instruments are plain calls. The event track edits an array you keep, so its
count goes in by reference; the dot chart returns where a click landed:

```cpp
#include <ccui/components.hpp>

double cups[8] = {8.0, 10.75, 12.25};
int cup_count = 3;
int selected_cup = -1;
float curve[97];

const ccui::DotSeries series[1] = {{curve, "Caffeine", true}};
ccui::DotChartOptions chart{};
chart.x_min = 6.0;
chart.x_max = 30.0;
chart.x_units = CUI_AXIS_HOURS;
chart.unit = "MG";
const ccui::DotChartResult plot = ccui::dot_chart(ui, "caffeine", series, 1, 97, &chart);
if (plot.clicked) add_cup(plot.x);            // x is in the chart's x units

ccui::EventTrackOptions track{};
track.step = 0.25;
track.units = CUI_AXIS_HOURS;
track.selected = &selected_cup;
ccui::event_track(ui, "cups", cups, cup_count, 8, 6.0, 30.0, &track);
```

`readout` shows one figure with its unit and a line of context, and
`dot_display` draws a line of text in the 5 by 7 dot font; neither takes focus.
`examples/caffeine.cpp` puts the four together.

Not wrapped: the draw calls (`cui_draw_*`; `ccui::canvas` takes the paint
callback), the code editor, diff and markdown views, the node editor, the
dockspace and inspector, doc tabs, the status bar, the log and hex views, the
flame graph, the curve, gradient and timeline editors. They stay available
through the C API:

```cpp
cui_code_editor_opts opts{};
opts.height = 320.0f;
cui_code_editor_ex(ui.get(), "source", buffer, sizeof buffer, &opts);
```

`Context::get()` is the escape hatch. Wrapping every one of CUI's two hundred
components would duplicate its docs and tests; CCUI grows where C++ users need
it.

## Dither components

CUI 1.5 draws several components in dots on an 8x8 ordered dither: the same in
every renderer, and never blended, so the fills stay crisp. CCUI wraps all of
them, and the option fields that switch them on keep their C names:

```cpp
ccui::ProgressOptions bar{};
bar.label = "Exporting";
bar.show_value = true;
bar.dither = true;                       // dots that thin out past the fill
ccui::progress(ui, 0.42f, &bar);

ccui::SpinnerOptions comet{};
comet.style = CUI_SPINNER_COMET;         // the ring, radius 14, in a button
ccui::spinner(ui, 14, &comet);

{
    ccui::SkeletonGroupOptions group{};
    group.dither = true;
    [[maybe_unused]] auto placeholders = ccui::skeleton_group(ui, group);
    ccui::skeleton(ui, CUI_FILL, 88);
    ccui::skeleton(ui, CUI_PCT(60), 12);
}                                        // one shine over all of them

ccui::ChartOptions chart{};
chart.dither = true;
chart.stacked = true;
ccui::line_chart(ui, "requests", series, 2, &chart);
```

`ccui::pattern_meter` is the dotted usage bar with a legend of densities, and
`ccui::status_spinner` resolves a busy status into a check or a cross:

```cpp
static const ccui::MeterPart parts[] = {{"Photos", 81}, {"Video", 58}};
ccui::PatternMeterOptions meter{};
meter.total = 256;
meter.unit = "GB";
ccui::pattern_meter(ui, "storage", parts, 2, &meter);

ccui::status_spinner(ui, "save", saving ? CUI_STATUS_BUSY : ok ? CUI_STATUS_SUCCESS
                                                               : CUI_STATUS_ERROR);
```

`ccui::veil` covers what is built inside it with moving dots and dissolves on a
click. The reveal flag is yours, and passing `changed` reports the frame a click
or a key flipped it:

```cpp
bool revealed = false;
{
    ccui::VeilOptions veil{};
    veil.label = "Sensitive image";
    veil.hint = "Click to show";
    veil.toggle = true;
    [[maybe_unused]] auto cover = ccui::veil(ui, "photo", revealed, veil);
    ccui::image(ui, thumbnail);
}                                        // cui_veil_end runs here
```

## Window state, toolbars and the canvas

`ccui::App` wraps CUI 1.5's window calls (see *First window* above), the grouped
and floating toolbar styles are `ToolbarOptions::style`, and the bars that float
over a canvas are their own components:

```cpp
{
    ccui::ToolbarOptions bar{};
    bar.style = CUI_TOOLBAR_GROUPED;
    [[maybe_unused]] auto tools = ccui::toolbar(ui, "tools", &bar);
    {
        [[maybe_unused]] auto group = ccui::toolbar_group(ui);
        ccui::ToolOptions undo{};
        undo.tooltip = "Undo";
        ccui::toolbar_button(ui, CUI_ICON_UNDO_2, &undo);
    }
    ccui::ToolOptions generate{};
    generate.tooltip = "Generate";
    ccui::toolbar_primary(ui, CUI_ICON_SPARKLES, &generate);
}

ccui::NodeView view{};                    // pan and zoom, shared with a node editor
ccui::CanvasControlsOptions zoom{};
zoom.no_fit = true;
if (ccui::canvas_controls(ui, "zoom", view, &zoom) & CUI_CANVAS_ZOOMED) { /* ... */ }

ccui::LiveUser people[2] = {{"Paul", {}, CUI_TONE_WARNING, 40.0f, 60.0f},
                            {"Kate", {}, CUI_TONE_INFO, 180.0f, 90.0f}};
ccui::live_cursors(ui, "cursors", people, 2);   // the last 2 fields are x and y
```

`ccui::format_bar` edits one `ccui::TextFormat` and returns `CUI_FORMAT_*`
flags, `ccui::result_card` shows a picture with its status and caption, and
`ccui::selection_bar` slides up under a list with the actions you pass.

## Board, title bar and the other CUI 1.6 additions

CUI 1.6's board is a canvas of freely placed boxes joined by lines. You own the
items and links; the board moves and resizes the rects you pass. `ccui::board`
and `ccui::board_item` are conditional scopes, and `ccui::board_menu` goes after
the board's own scope has closed:

```cpp
ccui::BoardOptions board_opts{};
board_opts.height = CUI_PX(360);
board_opts.snap = 8.0f;
{
    auto board = ccui::board(ui, "map", view, &board_opts);
    if (board) {
        int id;
        while (ccui::board_item_deleted(ui, id)) remove_item(id);
        while (ccui::board_link_removed(ui, id)) remove_link(id);
        int from, to;
        float x, y;
        while (ccui::board_link_created(ui, from, to)) add_link(from, to);
        while (ccui::board_link_dropped(ui, from, x, y)) add_item_joined_to(from, x, y);
        while (ccui::board_activated(ui, id, x, y)) id < 0 ? add_item(x, y) : open_item(id);

        for (item& it : items) {
            ccui::BoardItemOptions item_opts{};
            item_opts.tone = it.tone;
            auto box = ccui::board_item(ui, it.id, it.rect, &item_opts);
            if (box) {
                ccui::inline_edit(ui, "##title", it.title, sizeof it.title);
                /* any component except another board goes inside */
            }
        }
        for (link& l : links) {
            ccui::BoardLinkOptions link_opts{};
            link_opts.path = CUI_BOARD_ELBOW;
            link_opts.end_cap = CUI_BOARD_CAP_ARROW;
            link_opts.label = l.label;
            ccui::board_link(ui, l.id, l.from, l.to, &link_opts);
        }
    }
}   // cui_board_end runs here
ccui::BoardTarget target{};
{
    auto menu = ccui::board_menu(ui, "map", target);
    if (menu && target.item >= 0 && ccui::menu_item(ui, "Delete idea")) remove_item(target.item);
}
```

The option aliases are `BoardOptions`, `BoardItemOptions`, `BoardLinkOptions`,
`BoardPath`, `BoardDash`, `BoardCap` and `BoardTarget`. `board_selected` and
`board_label_changed` are forwarded too, and the board shares `NodeView` with
`canvas_controls` and `live_cursors`.

A window can draw its own title bar; `ccui::title_bar` is that top row, with or
without the system window buttons depending on the platform and
`cui_app_desc.custom_title_bar`:

```cpp
cui_app_desc desc{};
desc.custom_title_bar = true;
ccui::TitleBarOptions bar_opts{};
bar_opts.icon = CUI_ICON_NOTEBOOK_PEN;
bar_opts.title = "Notes";
{
    auto bar = ccui::title_bar(ui, "title", &bar_opts);
    ccui::search(ui, "find", query, sizeof query);
    ccui::spacer(ui);
    ccui::button(ui, "Share");
}
```

A sidebar can have a segment of its own with `TitleBarOptions::no_window_buttons`;
check `app.custom_title_bar()` to know whether the application draws the caption.

The smaller CUI 1.6 additions forward through the existing headers:

- `ccui::table_reveal_row`, `ccui::table_group_row` with `TableGroupRowOptions`;
  `TableColumn::descending_first`, `TableOptions::plain`, `GridColumn::descending_first`.
- `ccui::json_view_selected_path` and `json_view_selected_value` after
  `json_view` in the same id scope; `JsonOptions::max_nodes` and `plain`.
- `ccui::command_palette_query`; `TabsOptions::badges` and `size`,
  `MetricOptions::color`, `WeekOptions::plain`, `GanttOptions::plain`,
  `CoverageOptions::plain`, `GraphOptions::plain`, node-editor `plain`.
- `GraphEdge::weight`, `label`, `style` and `tone`; `TraceOptions` (and the raw
  `cui_flame_opts`) for `colors`, `clock_epoch`, `utc` and `gutter_width`, and
  the trace result's `hovered_track`, `has_hover_time` and `hover_time`.
- `cui_strings.day_first`, `cui_ctx_desc.load_system_cjk`, the punctuation
  keys `CUI_KEY_LEFT_BRACKET` through `CUI_KEY_GRAVE`, and the new
  `cui_platform_iface` hooks are fields and values of the C types CCUI keeps
  as aliases, so they need no extra wrapper.

## Voice

CUI 1.5 replaced the voice orb with a family built on one dot waveform. CCUI
wraps it; the app still owns the audio:

```cpp
float levels[600];                        // the levels you measured, newest last
ccui::VoiceWaveOptions wave{};
ccui::voice_wave(ui, "mic", levels, count, &wave);

ccui::VoiceNote note{};
note.levels = stored;
note.count = stored_count;
note.duration = 9.0f;
note.speed = 1.0f;
ccui::voice_note(ui, "note", note);       // moves note.position when the user seeks

ccui::VoiceSessionOptions session{};
session.owners = owners;                  // CUI_VOICE_YOU or CUI_VOICE_REPLY per level
session.transcript = spoken;
session.muted = &muted;
ccui::voice_session(ui, "call", CUI_VOICE_LISTENING, levels, count, &session);
```

`ccui::voice_resample` keeps a short waveform with a message, and the chat
composer records with `ComposerOptions::mic` and `recording`. `voice_orb` still
builds, as CUI keeps it for existing code.

## Renderers

`ccui::SwRenderer` and `ccui::GlRenderer` are the renderers every CUI build has.
In a build with `CUI_D3D12`, `CUI_VULKAN` or `CUI_METAL` there is also
`ccui::GpuRenderer`, one per platform, which draws the same draw data into the
window's own swapchain:

```cpp
#include <ccui/render.hpp>

#if CCUI_HAS_GPU_RENDERER
auto gpu = ccui::GpuRenderer::try_create(native_window, true);
if (gpu) { /* use gpu->iface() as the context's renderer */ }
#endif
```

`CCUI_HAS_GPU_RENDERER` is `0` in a build without one, so the code that uses it
compiles away instead of failing to link. `Texture::update` writes a rectangle of
an existing RGBA8 texture in place, for live video, a camera preview or a
dynamic bitmap. `Texture::load_memory` makes a texture from PNG or JPEG bytes;
it returns an empty texture for other data. `DrawDataView::scroll_blits()` and
`scroll_blit_count()` expose CUI 1.6's optional whole-pixel vertical scroll
hints, with `ccui::ScrollBlit` as the element type.

## Naming differences

C++ keywords cannot be function names:

| C | CCUI |
|---|---|
| `cui_switch_ex` | `ccui::toggle` |

Options structs keep their C names and layout through aliases:

```cpp
ccui::ButtonOptions button{};
button.variant = CUI_BUTTON_PRIMARY;
```

With C++20, designated initializers still work because the aliases are the C
aggregates:

```cpp
ccui::ButtonOptions button{.variant = CUI_BUTTON_PRIMARY};
```

## Threading

A `cui_ctx` is not thread safe: use it from one thread. As in C, several
contexts may live on several threads, each used by its own thread. The software
renderer parallelizes internally. CCUI adds no locks. For a worker that wakes a
running app, call `app.wake()` after publishing its result and join the worker
before destroying the app.
