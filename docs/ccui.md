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
- Version: 1.4.0; CCUI carries CUI's version and needs CUI 1.4 or newer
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

`-DCCUI_BUILD_EXAMPLES=OFF` and `-DCCUI_BUILD_TESTS=OFF` skip those targets;
`-DCCUI_USE_SYSTEM_CUI=ON` uses an installed CUI instead of `CUI/`.

To install and consume the package:

```sh
cmake --install build --prefix /your/prefix
```

```cmake
find_package(cui 1.4 CONFIG REQUIRED)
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

Because it drives the loop itself, `ccui::run` does not install CUI's live-resize
callback: while the user drags a window edge (the modal resize loop on Windows
and macOS) the last frame is re-presented, and the UI is rebuilt at the new size
on the next normal frame. If that matters, use `cui_app_run` or a custom loop
with `cui_app_frame`; CUI has no public setter for the callback.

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
with annotations, event track, readouts and a dot-matrix display) and `gallery`
(27 pages that cover most of CUI: actions, inputs, pickers, capture, disclosure,
data grid, code, media, planning, charts, instruments, motion, AI, audio, files
and developer tools).

The gallery keeps the three-file layout of its C original: `gallery.cpp` (the
window), `gallery_ui.cpp` (the core component pages, sidebar and overlays) and
`gallery_more.cpp` (the extended pages). It is built with `CCUI_BUILD_EXAMPLES=ON`
(the default for a top-level build); `tests/gallery_smoke.cpp` builds every page
headlessly in CTest.

## What CCUI owns

| C | CCUI | Rule |
|---|---|---|
| `cui_ctx*` | `ccui::Context` | Move-only owner; null after a move |
| borrowed `cui_ctx*` | `ccui::ContextRef` | Copyable, never destroys |
| `cui_app*` | `ccui::App` | Owns its context; `app.ui()` borrows |
| `cui_sw_renderer*` | `ccui::SwRenderer` | Must outlive the context |
| `cui_gl_renderer*` | `ccui::GlRenderer` | Destroy while the GL context is current |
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
if (dark) ccui::set_theme(ui, CUI_THEME_DARK);
ccui::theme(ui)->font_scale = 1.1f;             // edit the live theme
```

`ccui::clip(ui, rect)` is a scope that clips child drawing; `ccui::time(ui)` is
the seconds since the context was created.

## Wrapped components

`<ccui/ccui.hpp>` wraps the components most screens are built from.

Layout and identity:

`box`, `row`, `column`, `card`, `scroll`, `split`, `split_next`, `spacer`,
`gap`, `separator`, `make_id`, `id_scope`, `disabled_scope`, `clip`.

Frame queries and settings:

`viewport_size`, `time`, `delta_time`, `key_pressed`, `key_down`, `shortcut`,
`key_mods`, `wants_keyboard`, `wants_mouse`, `request_redraw`, `is_disabled`,
`last_id`, `last_rect`, `color_of`, `theme_mode`, `set_theme`, `accent`,
`set_accent`, `theme`, `set_reduced_motion`.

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
`menu_item`, `menu_separator`, `menu_label`, `tooltip`, `dialog_footer`,
`user_menu`, `toast`, `toast_action_clicked`, `toast_dismiss`, `alert`,
`progress`, `progress_ring`, `spinner`, `skeleton`, `badge`, `avatar`,
`avatar_group`, `empty_state`, `number_roll`, `copy_button`, `timeline_item`.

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

- Layout extras: `scroll_to`, `canvas`, `virtual_list`, `reorder`,
  `reorder_item`, `tree_cell`.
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
- Capture: `dropzone`, `dropped_file`, `avatar_upload`, `signature_pad`.
- Disclosure: `banner`, `hover_card`, `confirm_popover`, `expandable_text`,
  `expandable_card`, `countdown`, `checklist`, `toc`, `toc_anchor`.
- Data: `filter_bar`, `data_grid`, `data_grid_row`, `data_grid_cell`,
  `data_grid_cell_text`, `data_grid_cell_edit`, `data_grid_edit`, `code_block`,
  `json_view`.
- Conversation and media: `comment`, `presence`, `counter`, `ticker`,
  `carousel`, `carousel_slide`, `image_viewer`, `cropper`, `image_compare`,
  `card_stack`, `card_stack_item`.
- Planning: `kanban`, `kanban_column`, `kanban_card`, `week_calendar`,
  `month_calendar`, `gantt`.
- Charts: `line_chart`, `bar_chart`, `donut_chart`, `sparkline`, `heatmap`,
  `calendar_heatmap`, `treemap`, `radar_chart`, `funnel`, `sankey`, `waffle`,
  `split_bar`, `bar_list`, `activity_rings`, `scatter_chart`, `radial_gauge`,
  `candlestick`.
- Instruments: `dot_chart`, `event_track`, `readout`, `dot_display`, with the
  `ChartAnnotation`, `DotSeries`, `DotChartOptions`, `DotChartResult`,
  `EventTrackOptions`, `EventTrackResult`, `ReadoutOptions` and
  `DotDisplayOptions` aliases. Line and bar charts take the same
  `ChartAnnotation` array in `ChartOptions`, and `CUI_AXIS_HOURS` labels an axis
  as times of day.
- Motion and desktop: `shimmer_text`, `text_reveal`, `word_rotate`,
  `gradient_text`, `loader`, `spotlight`, `dock`, `dock_item`,
  `dock_separator`, `control_tile`, `now_playing`, `waveform`, `tab_bar`.
- AI and audio: `voice_orb`, `knob`, `fader`, `level_meter`, `tour`.
- Files: `file_browser`, `file_picker`, `fs_list`, `terminal`,
  `terminal_init`, `terminal_write`, `terminal_printf`, `terminal_clear`.
- Developer tools: `kv_editor`, `problems`, `pipeline`, `query_builder`,
  `query_text`, `schedule_picker`, `keymap`, `commit_graph`, `graph_view`,
  `waterfall`, `trace_view`, `trace_sort`, `regex_tester`, `test_explorer`,
  `stack_trace`, `request_bar`, `response_status`, `uptime`,
  `time_histogram`, `coverage`, `blame`, `feature_flags`, `api_explorer`.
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

`data_grid`, `reorder`, `swipe_item`, `card_stack` and `kanban` have such a
guard. A conditional `Scope`, such as `dialog`, `menu`, `tree` or `table`, goes
in the `if` initializer so that it closes at the end of the statement, exactly
like CUI's `CUI__SCOPE_IF`:

```cpp
if (auto menu = ccui::menu(ui, "Options", options)) {
    ccui::menu_item(ui, "Rename");
}                                 // cui_menu_end runs here
```

Declaring the scope before the `if` would keep it open to the end of the
enclosing block and nest the components that follow.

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
dockspace and inspector, doc tabs, toolbar and status bar, the log and hex
views, the flame graph, the curve, gradient and timeline editors and the tree
table. They stay available through the C API:

```cpp
cui_code_editor_opts opts{};
opts.height = 320.0f;
cui_code_editor_ex(ui.get(), "source", buffer, sizeof buffer, &opts);
```

`Context::get()` is the escape hatch. Wrapping every one of CUI's 190 components
would duplicate its docs and tests; CCUI grows where C++ users need it.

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
renderer parallelizes internally. CCUI adds no locks.
