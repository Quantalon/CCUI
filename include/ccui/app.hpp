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

class App {
public:
    App() noexcept = default;

    explicit App(const cui_app_desc& desc) : app_(cui_app_create(&desc)) {
#if CCUI_HAS_EXCEPTIONS
        if (!app_) throw std::runtime_error("ccui: cui_app_create failed");
#endif
    }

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

    void set_size(int width, int height) {
        if (app_) cui_app_set_size(app_, width, height);
    }
    cui_vec2 size() const noexcept {
        return app_ ? cui_app_size(app_) : cui_vec2{0.0f, 0.0f};
    }

    void maximize() noexcept {
        if (app_) cui_app_maximize(app_);
    }
    void minimize() noexcept {
        if (app_) cui_app_minimize(app_);
    }

    void fullscreen() noexcept {
        if (app_) cui_app_fullscreen(app_);
    }

    void restore() noexcept {
        if (app_) cui_app_restore(app_);
    }

    WindowState window_state() const noexcept {
        return app_ ? cui_app_window_state(app_) : CUI_WINDOW_NORMAL;
    }

    void set_position(int x, int y) noexcept {
        if (app_) cui_app_set_position(app_, x, y);
    }

    bool placement(WindowPlacement& out) const noexcept {
        return app_ && cui_app_placement(app_, &out);
    }

    void follow_system_theme(bool follow) noexcept {
        if (app_) cui_app_follow_system_theme(app_, follow);
    }

    void wake() noexcept {
        if (app_) cui_app_wake(app_);
    }

    void set_live_frame(LiveFrame frame, void* user = nullptr) noexcept {
        if (app_) cui_app_set_live_frame(app_, frame, user);
    }

    void set_intercept_close(bool intercept) noexcept {
        if (app_) cui_app_set_intercept_close(app_, intercept);
    }
    bool close_requested() const noexcept {
        return app_ && cui_app_close_requested(app_);
    }

    bool set_custom_title_bar(bool custom) noexcept {
        return app_ && cui_app_set_custom_title_bar(app_, custom);
    }
    bool custom_title_bar() const noexcept {
        return app_ && cui_app_custom_title_bar(app_);
    }

    bool set_backdrop(WindowBackdrop backdrop) noexcept {
        return app_ && cui_app_set_backdrop(app_, backdrop);
    }
    WindowBackdrop backdrop() const noexcept {
        return app_ ? cui_app_backdrop(app_) : CUI_BACKDROP_NONE;
    }

    void set_backdrop_opacity(std::uint8_t opacity) noexcept {
        if (app_) cui_app_set_backdrop_opacity(app_, opacity);
    }
    std::uint8_t backdrop_opacity() const noexcept {
        return app_ ? cui_app_backdrop_opacity(app_) : std::uint8_t{0};
    }

    void set_sw_threads(int threads) noexcept {
        if (app_) cui_app_set_sw_threads(app_, threads);
    }

    bool is_software() const noexcept { return app_ && cui_app_is_software(app_); }

    const char* backend() const noexcept { return app_ ? cui_app_backend(app_) : ""; }

    void* native_window() const noexcept { return app_ ? cui_app_native_window(app_) : nullptr; }

    void* native_display() const noexcept {
        return app_ ? cui_app_native_display(app_) : nullptr;
    }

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

}

template <class Frame>
int run(const cui_app_desc& desc, Frame&& frame) {
    App app(desc);
    return detail::run_app(app, std::forward<Frame>(frame));
}

template <class Frame>
int run_with_backdrop(const cui_app_desc& desc, WindowBackdrop backdrop,
                      std::uint8_t backdrop_opacity, Frame&& frame) {
    App app(desc, backdrop, backdrop_opacity);
    return detail::run_app(app, std::forward<Frame>(frame));
}

}

#endif
