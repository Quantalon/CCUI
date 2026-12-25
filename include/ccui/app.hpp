/*
 * CCUI app layer: a window and an event loop for C++ callbacks.
 *
 * This header is separate from <ccui/ccui.hpp> so CUI_WITH_APP=OFF and
 * engine integrations do not pull the window layer.
 */
#ifndef CCUI_APP_H
#define CCUI_APP_H

#include "core.hpp"

#include <cui/cui_app.h>

#include <cstddef>
#include <type_traits>

namespace ccui {

using FileDialogOptions = cui_file_dialog_opts;
using WindowPlacement = cui_window_placement;
using WindowState = cui_window_state;
using WindowBackdrop = cui_window_backdrop;
using LiveFrame = void (*)(cui_ctx*, void*);

/* Owns a cui_app. The context inside is borrowed through ui(). */
class App {
public:
    App() noexcept = default;

    explicit App(const cui_app_desc& desc) : app_(cui_app_create(&desc)) {
#if CCUI_HAS_EXCEPTIONS
        if (!app_) throw std::runtime_error("ccui: cui_app_create failed");
#endif
    }

    /* Creates the window with a backdrop requested before it is shown. Check
     * backdrop() for the role actually applied; unsupported roles are opaque. */
    App(const cui_app_desc& desc, WindowBackdrop backdrop, std::uint8_t backdrop_opacity = 0)
        : app_(cui_app_create_with_backdrop(&desc, backdrop, backdrop_opacity)) {
#if CCUI_HAS_EXCEPTIONS
        if (!app_) throw std::runtime_error("ccui: cui_app_create_with_backdrop failed");
#endif
    }

    ~App() { cui_app_destroy(app_); }

    App(App&& other) noexcept : app_(std::exchange(other.app_, nullptr)) {}

    App& operator=(App&& other) noexcept {
        if (this != &other) {
            cui_app_destroy(app_);
            app_ = std::exchange(other.app_, nullptr);
        }
        return *this;
    }

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    static std::optional<App> try_create(const cui_app_desc& desc) {
        App app;
        app.app_ = cui_app_create(&desc);
        if (!app.app_) return std::nullopt;
        return app;
    }

    static std::optional<App> try_create(const cui_app_desc& desc, WindowBackdrop backdrop,
                                         std::uint8_t backdrop_opacity = 0) {
        App app;
        app.app_ = cui_app_create_with_backdrop(&desc, backdrop, backdrop_opacity);
        if (!app.app_) return std::nullopt;
        return app;
    }

    /* Presents the previous frame, waits, then begins a new one. False when the
     * window closes or quit() was called. */
    bool frame() { return app_ && cui_app_frame(app_); }

    ContextRef ui() const noexcept {
        return app_ ? ContextRef(cui_app_ui(app_)) : ContextRef{};
    }

    void quit() noexcept {
        if (app_) cui_app_quit(app_);
    }

    void set_title(zstring title) {
        if (app_) cui_app_set_title(app_, title.c_str());
    }

    /* The window's size in logical points, the same units as cui_app_desc. */
    void set_size(int width, int height) {
        if (app_) cui_app_set_size(app_, width, height);
    }
    cui_vec2 size() const noexcept {
        return app_ ? cui_app_size(app_) : cui_vec2{0.0f, 0.0f};
    }

    /* As the title bar's buttons do. maximize also works on the first frame of a
     * cui_app_run callback; with App::frame() it is fine right after creation. */
    void maximize() noexcept {
        if (app_) cui_app_maximize(app_);
    }
    void minimize() noexcept {
        if (app_) cui_app_minimize(app_);
    }
    /* Fills the window's display with its content, without a title bar, border
     * or taskbar. */
    void fullscreen() noexcept {
        if (app_) cui_app_fullscreen(app_);
    }
    /* Undoes a maximize, a minimize or a fullscreen. */
    void restore() noexcept {
        if (app_) cui_app_restore(app_);
    }

    /* Normal, maximized, minimized or fullscreen, as the system reports it now. On X11 the
     * window manager applies a request a few frames later. */
    WindowState window_state() const noexcept {
        return app_ ? cui_app_window_state(app_) : CUI_WINDOW_NORMAL;
    }

    /* Moves the top-left corner of the window's content, in desktop coordinates. */
    void set_position(int x, int y) noexcept {
        if (app_) cui_app_set_position(app_, x, y);
    }

    /* The normal size and place, and whether the window is or comes back
     * maximized, also while it is maximized or minimized: what an app saves when
     * it closes and hands back as cui_app_desc.placement to reopen there. */
    bool placement(WindowPlacement& out) const noexcept {
        return app_ && cui_app_placement(app_, &out);
    }

    /* Starts or stops following the OS light/dark setting, for a Light / Dark /
     * System switcher. Stopping keeps the current theme. */
    void follow_system_theme(bool follow) noexcept {
        if (app_) cui_app_follow_system_theme(app_, follow);
    }

    /* Wakes the window thread from another thread after publishing a result.
     * The App must outlive the call; join workers before it is destroyed. */
    void wake() noexcept {
        if (app_) cui_app_wake(app_);
    }

    /* The loop form's frame function for live resizing; pass the function your
     * loop uses to build its components. NULL shows the last frame again. Call
     * on the window thread. */
    void set_live_frame(LiveFrame frame, void* user = nullptr) noexcept {
        if (app_) cui_app_set_live_frame(app_, frame, user);
    }

    /* Ask before closing for unsaved work. A request keeps the loop running and
     * close_requested() returns true once; quit() then closes. */
    void set_intercept_close(bool intercept) noexcept {
        if (app_) cui_app_set_intercept_close(app_, intercept);
    }
    bool close_requested() const noexcept {
        return app_ && cui_app_close_requested(app_);
    }

    /* Switches between the native caption and one drawn with ccui::title_bar on
     * the same window. Returns false if unsupported. */
    bool set_custom_title_bar(bool custom) noexcept {
        return app_ && cui_app_set_custom_title_bar(app_, custom);
    }
    bool custom_title_bar() const noexcept {
        return app_ && cui_app_custom_title_bar(app_);
    }

    /* Switches the window backdrop at runtime. Returns true when the requested
     * role is in use immediately; read backdrop() for the role actually applied. */
    bool set_backdrop(WindowBackdrop backdrop) noexcept {
        return app_ && cui_app_set_backdrop(app_, backdrop);
    }
    WindowBackdrop backdrop() const noexcept {
        return app_ ? cui_app_backdrop(app_) : CUI_BACKDROP_NONE;
    }
    /* Opacity for CUI_BACKDROP_TRANSLUCENT only: 0 is transparent, 255 opaque. */
    void set_backdrop_opacity(std::uint8_t opacity) noexcept {
        if (app_) cui_app_set_backdrop_opacity(app_, opacity);
    }
    std::uint8_t backdrop_opacity() const noexcept {
        return app_ ? cui_app_backdrop_opacity(app_) : std::uint8_t{0};
    }

    /* How many threads the software renderer draws with, 1 to 32 (clamped).
     * 1 draws on the window thread alone. Call on the window thread. */
    void set_sw_threads(int threads) noexcept {
        if (app_) cui_app_set_sw_threads(app_, threads);
    }

    /* True when the software renderer is drawing. */
    bool is_software() const noexcept { return app_ && cui_app_is_software(app_); }

    /* "win32", "cocoa", "x11", "wayland", "sdl2" or "glfw". */
    const char* backend() const noexcept { return app_ ? cui_app_backend(app_) : ""; }

    /* HWND, NSWindow*, X11 Window (cast to uintptr_t), SDL_Window* or GLFWwindow*. */
    void* native_window() const noexcept { return app_ ? cui_app_native_window(app_) : nullptr; }

    /* The X11 Display* or Wayland wl_display* behind native_window(), or NULL. */
    void* native_display() const noexcept {
        return app_ ? cui_app_native_display(app_) : nullptr;
    }

    /* A blocking native file dialog. Writes the chosen UTF-8 path to out. */
    bool file_dialog(const cui_file_dialog_opts& opts, char* out, std::size_t cap) const noexcept {
        return app_ && cui_app_file_dialog(app_, &opts, out, cap);
    }

    bool open_url(const char* url) const noexcept {
        return url != nullptr && cui_app_open_url(url);
    }

    cui_app* get() const noexcept { return app_; }
    explicit operator bool() const noexcept { return app_ != nullptr; }

private:
    cui_app* app_ = nullptr;
};

namespace detail {

template <class Frame>
int run_app(App& app, Frame&& frame) {
    static_assert(std::is_invocable_v<Frame&, ContextRef> ||
                      std::is_invocable_v<Frame&, App&, ContextRef>,
                  "ccui::run: the callback must take (ContextRef) or (App&, ContextRef)");

    if (!app) return 1;
    while (app.frame()) {
        if constexpr (std::is_invocable_v<Frame&, App&, ContextRef>)
            frame(app, app.ui());
        else
            frame(app.ui());
    }
    return 0;
}

} // namespace detail

/* Creates the app, runs frame(...) until the window closes, and destroys the
 * app. Unlike cui_app_run, the callback may be a capturing lambda and may
 * throw: ~App() still runs before the exception leaves this function.
 *
 * The callback takes either ContextRef, or App& and ContextRef when it needs
 * the window (for example app.quit()).
 *
 * When exceptions are enabled, a failure to create the window throws
 * std::runtime_error from App's constructor. With exceptions disabled it
 * returns 1; otherwise it returns 0.
 */
template <class Frame>
int run(const cui_app_desc& desc, Frame&& frame) {
    App app(desc);
    return detail::run_app(app, std::forward<Frame>(frame));
}

/* As run(), with the window opened with a backdrop as cui_app_run_with_backdrop
 * does. Check app.backdrop() for the role actually applied. */
template <class Frame>
int run_with_backdrop(const cui_app_desc& desc, WindowBackdrop backdrop,
                      std::uint8_t backdrop_opacity, Frame&& frame) {
    App app(desc, backdrop, backdrop_opacity);
    return detail::run_app(app, std::forward<Frame>(frame));
}

} // namespace ccui

#endif /* CCUI_APP_H */
