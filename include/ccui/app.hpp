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

/* Owns a cui_app. The context inside is borrowed through ui(). */
class App {
public:
    App() noexcept = default;

    explicit App(const cui_app_desc& desc) : app_(cui_app_create(&desc)) {
#if CCUI_HAS_EXCEPTIONS
        if (!app_) throw std::runtime_error("ccui: cui_app_create failed");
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
    /* Undoes a maximize or a minimize. */
    void restore() noexcept {
        if (app_) cui_app_restore(app_);
    }

    /* Normal, maximized or minimized, as the system reports it now. On X11 the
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

    /* True when the software renderer is drawing. */
    bool is_software() const noexcept { return app_ && cui_app_is_software(app_); }

    /* "win32", "cocoa", "x11", "wayland", "sdl2" or "glfw". */
    const char* backend() const noexcept { return app_ ? cui_app_backend(app_) : ""; }

    /* HWND, NSWindow*, X11 Window (cast to uintptr_t), SDL_Window* or GLFWwindow*. */
    void* native_window() const noexcept { return app_ ? cui_app_native_window(app_) : nullptr; }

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
    static_assert(std::is_invocable_v<Frame&, ContextRef> ||
                      std::is_invocable_v<Frame&, App&, ContextRef>,
                  "ccui::run: the callback must take (ContextRef) or (App&, ContextRef)");

    App app(desc);
    if (!app) return 1;
    while (app.frame()) {
        if constexpr (std::is_invocable_v<Frame&, App&, ContextRef>)
            frame(app, app.ui());
        else
            frame(app.ui());
    }
    return 0;
}

} // namespace ccui

#endif /* CCUI_APP_H */
