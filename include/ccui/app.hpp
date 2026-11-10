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
