# CCUI

CCUI is a header-only C++17 wrapper around [CUI](https://github.com/yappologistic/CUI), a
native immediate-mode UI library written in C99. It keeps CUI's C ABI and behavior and
adds the parts a C++ program expects: RAII owners, scope guards, `std::string_view`-safe
strings, `std::optional` construction and frame callbacks that can capture.

The library is still `cui`. CCUI adds one include directory and a CMake interface target;
there is no new binary, no new ABI and no new runtime dependency. The C API remains the
source of truth and the escape hatch: components that are not wrapped are one `ui.get()`
away.

- Namespace: `ccui`
- Headers: `<ccui/ccui.hpp>` (core and widgets), `<ccui/components.hpp>` (charts,
  instruments, creative controls, voice, data grid, planning, media, developer tools and
  the other larger components), `<ccui/app.hpp>` (window and loop),
  `<ccui/render.hpp>` (renderers, textures, draw data)
- CMake target: `ccui::ccui`, links `cui::cui`, requires C++17 and CUI 1.5
- Version: 1.5.0, CCUI follows CUI's versions
- Design plan: [vibe/ccui-plan.md](vibe/ccui-plan.md)
- Guide: [docs/ccui.md](docs/ccui.md)

## Build

CUI is a git submodule; configure from the repository root:

```sh
git submodule update --init
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Options:

| Option | Default | Meaning |
|---|---|---|
| `CCUI_BUILD_EXAMPLES` | ON when top level | Build the `examples/` apps |
| `CCUI_BUILD_TESTS` | ON when top level | Build `ccui_test` and register it with CTest |
| `CCUI_USE_SYSTEM_CUI` | OFF | Use an installed CUI (`find_package(cui CONFIG)`) instead of `CUI/` |

The usual CUI options (`CUI_WITH_APP`, `CUI_TEXT_SHAPING`, `CUI_BUILD_SHARED`, ...) still
apply to the C library.

## Install and consume

```sh
cmake --install build --prefix /your/prefix
```

The install exports `ccui::ccui` and the `ccuiConfig.cmake` package, which finds CUI first:

```cmake
find_package(cui 1.5 CONFIG REQUIRED)
find_package(ccui CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ccui::ccui)
```

Or as a subdirectory, which builds the bundled CUI:

```cmake
add_subdirectory(CCUI)
target_link_libraries(my_app PRIVATE ccui::ccui)
```

## First window

```cpp
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

int main() {
    bool notifications = true;

    cui_app_desc desc{};
    desc.title = "Hello";
    desc.width = 420;
    desc.height = 300;

    return ccui::run(desc, [&](ccui::ContextRef ui) {
        cui_box page{};
        page.pad = 32;
        page.gap = 16;
        page.width = CUI_FILL;

        auto column = ccui::column(ui, page);   // ends with the scope
        ccui::heading(ui, "Hello, CUI", 2);
        ccui::toggle(ui, "Notifications", notifications);
        if (ccui::button(ui, "Save")) { /* ... */ }
    });
}
```

`ccui::run` accepts a capturing lambda and destroys the window if the callback throws.
The callback can also take `(ccui::App&, ccui::ContextRef)` when it needs the window,
for example to open a file dialog or call `app.quit()`.

For a headless or custom loop use `ccui::SwRenderer`/`ccui::GlRenderer`, `ccui::Context`
and `ccui::Frame`; see [docs/ccui.md](docs/ccui.md).

## Examples

`examples/` holds the CUI examples written again in C++, one file per app. They keep the
layout and behavior of their C counterparts so the two can be compared side by side:

| Example | What it shows |
|---|---|
| `hello` | the smallest app: column, text, switch, button |
| `todo` | owning state, a growing list, ids per row, a dialog, file saving |
| `settings` | forms, selects, sliders, theme and accent switching, dialog footer |
| `notes` | split view, context menus, command palette, native file dialog |
| `mail` | three panes, custom-painted rows, keyboard shortcuts |
| `tracker` | custom glyphs on canvases, sheet detail, timeline |
| `music` | painted cover art, equalizer, transport bar, redraw requests |
| `finance` | painted card, charts, progress rings, command palette |
| `dashboard` | sidebar, KPI strip, charts, table, pagination |
| `assistant` | chat, reasoning, tool calls, plan, sources, composer |
| `caffeine` | dot-matrix chart with annotations, event track, readouts, dot-matrix display |
| `gallery` | 30 pages covering most of CUI: every chart, the instruments, the dither components, the creative controls, the voice family, the data grid, the tree table, planning, media, audio, files and the developer tools |

The C originals are in `CUI/examples/`. The gallery keeps the three-file layout of
its C counterpart (`gallery.cpp`, `gallery_ui.cpp`, `gallery_more.cpp`); the other
examples are one file each. Each example is a CMake target named
`ccui_<example>`; the executables are written as
`<example>.exe` under `build/examples/<config>/` with the Visual Studio generator (or
`build/examples/` with Ninja or Makefiles).

## Repository layout

```
include/ccui/     the header-only library
examples/         the CUI examples in C++
tests/            ccui_test.cpp (CTest target)
docs/ccui.md      the user guide
vibe/             the design plan and this task's brief
CUI/              the CUI submodule
```

## Tests

`tests/ccui_test.cpp` builds one scene through the raw C API and the same scene through
CCUI, renders both with single-threaded software renderers and compares the RGBA buffers
byte for byte; the instruments and the dither components are compared the same way. It
also covers scopes, conditional dialogs, `zstring`, `state<T>`, textures, every wrapper
CUI 1.5 added and the `ccui::run` compile paths. `tests/gallery_smoke.cpp` builds all 30
gallery pages headlessly and checks that each one produces draw commands, in the wide and
the narrow layout. Run both with `ctest` or directly:

```sh
./build/tests/ccui_test        # VS generator: ./build/tests/Debug/ccui_test.exe
```
