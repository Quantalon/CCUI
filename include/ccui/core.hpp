#ifndef CCUI_CORE_H
#define CCUI_CORE_H

#include <cui/cui.h>

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#if defined(_MSVC_LANG)
#  define CCUI_CPLUSPLUS _MSVC_LANG
#else
#  define CCUI_CPLUSPLUS __cplusplus
#endif

#if CCUI_CPLUSPLUS < 201703L
#  error "CCUI requires C++17 or newer"
#endif

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
#  define CCUI_HAS_EXCEPTIONS 1
#else
#  define CCUI_HAS_EXCEPTIONS 0
#endif

#define CCUI_VERSION_MAJOR 1
#define CCUI_VERSION_MINOR 6
#define CCUI_VERSION_PATCH 0
#define CCUI_VERSION_STRING "1.6.0"

#if !defined(CUI_VERSION_MAJOR) || CUI_VERSION_MAJOR < 1 || \
    (CUI_VERSION_MAJOR == 1 && CUI_VERSION_MINOR < 6)
#  error "CCUI 1.6 requires CUI 1.6 or newer"
#endif

namespace ccui {

class zstring {
public:
    zstring() noexcept = default;
    zstring(std::nullptr_t) noexcept {}
    zstring(const char* s) noexcept : ptr_(s) {}
    zstring(const std::string& s) noexcept : ptr_(s.c_str()) {}
    zstring(std::string_view s) : owned_(s) {}

    const char* c_str() const noexcept {
        return owned_.empty() ? ptr_ : owned_.c_str();
    }

private:
    std::string owned_;
    const char* ptr_ = nullptr;
};

class ContextRef {
public:
    constexpr ContextRef() noexcept = default;
    constexpr ContextRef(cui_ctx* ui) noexcept : ui_(ui) {}

    constexpr cui_ctx* get() const noexcept { return ui_; }
    explicit constexpr operator bool() const noexcept { return ui_ != nullptr; }

private:
    cui_ctx* ui_ = nullptr;
};

class Context {
public:
    Context() noexcept = default;

    explicit Context(const cui_ctx_desc& desc) : ui_(cui_create(&desc)) {
#if CCUI_HAS_EXCEPTIONS
        if (!ui_) throw std::runtime_error("ccui: cui_create failed");
#endif
    }

    ~Context() { cui_destroy(ui_); }

    Context(Context&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}

    Context& operator=(Context&& other) noexcept {
        if (this != &other) {
            cui_destroy(ui_);
            ui_ = std::exchange(other.ui_, nullptr);
        }
        return *this;
    }

    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;

    static std::optional<Context> try_create(const cui_ctx_desc& desc) {
        Context ctx;
        ctx.ui_ = cui_create(&desc);
        if (!ctx.ui_) return std::nullopt;
        return ctx;
    }

    cui_ctx* get() const noexcept { return ui_; }
    ContextRef ref() const noexcept { return ContextRef(ui_); }
    explicit operator bool() const noexcept { return ui_ != nullptr; }
    operator ContextRef() const noexcept { return ContextRef(ui_); }

private:
    cui_ctx* ui_ = nullptr;
};

class [[nodiscard]] Scope {
public:
    Scope() noexcept = default;

    Scope(cui_ctx* ui, void (*end)(cui_ctx*)) noexcept
        : ui_(ui), end_(end), active_(ui != nullptr && end != nullptr) {}

    ~Scope() { close(); }

    Scope(Scope&& other) noexcept
        : ui_(other.ui_), end_(other.end_), active_(std::exchange(other.active_, false)) {}

    Scope& operator=(Scope&&) = delete;
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    void close() noexcept {
        if (active_) {
            active_ = false;
            end_(ui_);
        }
    }

    bool active() const noexcept { return active_; }
    explicit operator bool() const noexcept { return active_; }

private:
    cui_ctx* ui_ = nullptr;
    void (*end_)(cui_ctx*) = nullptr;
    bool active_ = false;
};

inline Scope scope_if(bool open, cui_ctx* ui, void (*end)(cui_ctx*)) noexcept {
    return open ? Scope(ui, end) : Scope{};
}

class Frame {
public:
    explicit Frame(ContextRef ui, float dt = 0.0f) : ui_(ui.get()) {
        assert(ui_ != nullptr && "ccui::Frame needs a live context");
        if (ui_) cui_begin_frame(ui_, dt);
    }

    ~Frame() { end(); }

    Frame(Frame&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}
    Frame& operator=(Frame&&) = delete;
    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;

    void end() noexcept {
        if (ui_) {
            cui_end_frame(ui_);
            ui_ = nullptr;
        }
    }

    bool active() const noexcept { return ui_ != nullptr; }

private:
    cui_ctx* ui_ = nullptr;
};

inline cui_vec2 viewport_size(ContextRef ui) noexcept { return cui_viewport_size(ui.get()); }
inline double time(ContextRef ui) noexcept { return cui_time(ui.get()); }

inline float delta_time(ContextRef ui) noexcept { return cui_delta_time(ui.get()); }

inline cui_id last_id(ContextRef ui) noexcept { return cui_last_id(ui.get()); }
inline cui_rect last_rect(ContextRef ui) noexcept { return cui_last_rect(ui.get()); }

inline cui_color color_of(ContextRef ui, cui_color value) noexcept {
    return cui_color_of(ui.get(), value);
}

inline bool key_pressed(ContextRef ui, cui_key key) noexcept {
    return cui_key_pressed(ui.get(), key);
}
inline bool key_down(ContextRef ui, cui_key key) noexcept { return cui_key_down(ui.get(), key); }

inline bool key_action_down(ContextRef ui, cui_key key) noexcept {
    return cui_key_action_down(ui.get(), key);
}
inline bool shortcut(ContextRef ui, int mods, cui_key key) noexcept {
    return cui_shortcut(ui.get(), mods, key);
}
inline int key_mods(ContextRef ui) noexcept { return cui_key_mods(ui.get()); }
inline bool wants_keyboard(ContextRef ui) noexcept { return cui_wants_keyboard(ui.get()); }
inline bool wants_mouse(ContextRef ui) noexcept { return cui_wants_mouse(ui.get()); }

inline void request_redraw(ContextRef ui) noexcept { cui_request_redraw(ui.get()); }

inline void request_wakeup(ContextRef ui, float seconds) noexcept {
    cui_request_wakeup(ui.get(), seconds);
}

inline void set_cursor(ContextRef ui, cui_cursor cursor) noexcept {
    cui_set_cursor(ui.get(), cursor);
}
inline cui_cursor get_cursor(ContextRef ui) noexcept { return cui_get_cursor(ui.get()); }

inline void set_clipboard_text(ContextRef ui, zstring text) {
    cui_set_clipboard_text(ui.get(), text.c_str());
}
inline const char* get_clipboard_text(ContextRef ui) noexcept {
    return cui_get_clipboard_text(ui.get());
}

inline cui_font font_add_system_fallback(ContextRef ui) noexcept {
    return cui_font_add_system_fallback(ui.get());
}

inline cui_id focused_id(ContextRef ui) noexcept { return cui_focused_id(ui.get()); }
inline bool window_focused(ContextRef ui) noexcept { return cui_window_focused(ui.get()); }

inline void focus_id(ContextRef ui, cui_id id) noexcept { cui_focus_id(ui.get(), id); }

inline void request_component_focus(ContextRef ui, cui_id id) noexcept {
    cui_request_component_focus(ui.get(), id);
}

inline bool component_has_input(ContextRef ui, cui_id id) noexcept {
    return cui_component_has_input(ui.get(), id);
}

inline bool focus_visible(ContextRef ui, cui_id id) noexcept {
    return cui_focus_visible(ui.get(), id);
}

inline bool is_disabled(ContextRef ui) noexcept { return cui_is_disabled(ui.get()); }

inline cui_theme_mode theme_mode(ContextRef ui) noexcept { return cui_get_theme_mode(ui.get()); }
inline void set_theme(ContextRef ui, cui_theme_mode mode) noexcept {
    cui_set_theme(ui.get(), mode);
}
inline cui_accent accent(ContextRef ui) noexcept { return cui_get_accent(ui.get()); }
inline void set_accent(ContextRef ui, cui_accent value) noexcept {
    cui_set_accent(ui.get(), value);
}

inline cui_theme* theme(ContextRef ui) noexcept { return cui_theme_get(ui.get()); }
inline void set_reduced_motion(ContextRef ui, bool reduced) noexcept {
    cui_set_reduced_motion(ui.get(), reduced);
}

inline Scope clip(ContextRef ui, cui_rect rect) {
    cui_push_clip(ui.get(), rect);
    return Scope(ui.get(), &cui_pop_clip);
}

inline cui_id make_id(ContextRef ui, zstring s) {
    return cui_make_id(ui.get(), s.c_str());
}

inline Scope id_scope(ContextRef ui, zstring s) {
    cui_push_id(ui.get(), s.c_str());
    return Scope(ui.get(), &cui_pop_id);
}

inline Scope id_scope(ContextRef ui, int value) {
    cui_push_id_int(ui.get(), value);
    return Scope(ui.get(), &cui_pop_id);
}

inline Scope disabled_scope(ContextRef ui, bool disabled = true) {
    cui_push_disabled(ui.get(), disabled);
    return Scope(ui.get(), &cui_pop_disabled);
}

inline void set_click_on_press(ContextRef ui, bool enabled) noexcept {
    cui_set_click_on_press(ui.get(), enabled);
}
inline bool is_click_on_press(ContextRef ui) noexcept {
    return cui_is_click_on_press(ui.get());
}

inline Scope click_on_press_scope(ContextRef ui, bool enabled = true) {
    cui_push_click_on_press(ui.get(), enabled);
    return Scope(ui.get(), &cui_pop_click_on_press);
}

inline Scope focus_scope(ContextRef ui, cui_id id, bool active = true) {
    cui_push_focus_scope(ui.get(), id, active);
    return Scope(ui.get(), &cui_pop_focus_scope);
}

inline Scope focus_scope(ContextRef ui, zstring id, bool active = true) {
    return focus_scope(ui, cui_make_id(ui.get(), id.c_str()), active);
}

using WindowFrame = cui_window_frame;
using WindowButton = cui_window_button;
using TitleBarHit = cui_title_bar_hit;

inline TitleBarHit title_bar_hit_test(ContextRef ui, float x, float y) noexcept {
    return cui_title_bar_hit_test(ui.get(), x, y);
}

using InputEvent = cui_input_event;
using InputEventKind = cui_input_event_kind;
using InputHook = cui_input_hook_fn;
using InputRoute = cui_input_route_fn;

inline void set_input_hook(ContextRef ui, InputHook hook, void* user = nullptr) noexcept {
    cui_set_input_hook(ui.get(), hook, user);
}

inline void dispatch_input(ContextRef ui, const InputEvent& event, InputRoute route,
                           void* user = nullptr) noexcept {
    cui_dispatch_input(ui.get(), &event, route, user);
}

inline bool input_repeated(ContextRef ui) noexcept { return cui_input_repeated(ui.get()); }

inline void input_touch(ContextRef ui, int finger, bool down, float x, float y) noexcept {
    cui_input_touch(ui.get(), finger, down, x, y);
}
inline void input_touch_move(ContextRef ui, int finger, float x, float y) noexcept {
    cui_input_touch_move(ui.get(), finger, x, y);
}
inline void input_touch_cancel(ContextRef ui, int finger) noexcept {
    cui_input_touch_cancel(ui.get(), finger);
}
inline int touch_count(ContextRef ui) noexcept { return cui_touch_count(ui.get()); }
inline bool touch_down(ContextRef ui, int finger = -1) noexcept {
    return cui_touch_down(ui.get(), finger);
}
inline bool touch_pressed(ContextRef ui, int finger = -1) noexcept {
    return cui_touch_pressed(ui.get(), finger);
}
inline bool touch_released(ContextRef ui, int finger = -1) noexcept {
    return cui_touch_released(ui.get(), finger);
}

inline cui_vec2 touch_pos(ContextRef ui, int finger = -1) noexcept {
    return cui_touch_pos(ui.get(), finger);
}

inline void* frame_alloc(ContextRef ui, std::size_t size) noexcept {
    return cui_frame_alloc(ui.get(), size);
}

template <class T>
inline T* frame_alloc(ContextRef ui, std::size_t count = 1) noexcept {
    static_assert(std::is_trivially_destructible<T>::value,
                  "ccui::frame_alloc<T>: the arena does not run destructors");
    return static_cast<T*>(cui_frame_alloc(ui.get(), sizeof(T) * count));
}

inline char* frame_strdup(ContextRef ui, zstring s) noexcept {
    return cui_frame_strdup(ui.get(), s.c_str());
}

inline Scope box(ContextRef ui, const cui_box& opts = {}) {
    (void)cui_box_begin(ui.get(), &opts);
    return Scope(ui.get(), &cui_box_end);
}

inline Scope row(ContextRef ui, const cui_box& opts = {}) {
    (void)cui_row_begin(ui.get(), &opts);
    return Scope(ui.get(), &cui_box_end);
}

inline Scope column(ContextRef ui, const cui_box& opts = {}) {
    (void)cui_column_begin(ui.get(), &opts);
    return Scope(ui.get(), &cui_box_end);
}

inline Scope card(ContextRef ui, const cui_card_opts& opts = {}, bool* clicked = nullptr) {
    const bool pressed = cui_card_begin(ui.get(), &opts);
    if (clicked) *clicked = pressed;
    return Scope(ui.get(), &cui_card_end);
}

inline Scope scroll(ContextRef ui, const cui_scroll_opts& opts = {}) {
    cui_scroll_begin(ui.get(), &opts);
    return Scope(ui.get(), &cui_scroll_end);
}

inline Scope split(ContextRef ui, zstring id, float& ratio, const cui_split_opts& opts = {}) {
    cui_split_begin(ui.get(), id.c_str(), &ratio, &opts);
    return Scope(ui.get(), &cui_split_end);
}

inline void split_next(ContextRef ui) { cui_split_next(ui.get()); }
inline void spacer(ContextRef ui) { cui_spacer(ui.get()); }
inline void gap(ContextRef ui, float size) { cui_gap(ui.get(), size); }
inline void separator(ContextRef ui) { cui_separator(ui.get()); }

inline void scroll_reveal(ContextRef ui, zstring scroll_id, cui_id row) {
    cui_scroll_reveal(ui.get(), scroll_id.c_str(), row);
}

namespace detail {

template <class T>
struct state_holder {
    T* value;
};

template <class T>
void state_free(cui_ctx*, void* data) noexcept {
    auto* holder = static_cast<state_holder<T>*>(data);
    delete holder->value;
    holder->value = nullptr;
}

}

template <class T, class... Args>
T& state(ContextRef ui, cui_id id, Args&&... args) {
    static_assert(!std::is_array<T>::value, "ccui::state<T>: T must not be an array");
    static_assert(!std::is_const<T>::value, "ccui::state<T>: T must not be const");
    auto* holder = static_cast<detail::state_holder<T>*>(
        cui_state(ui.get(), id, sizeof(detail::state_holder<T>)));
    if (!holder->value) {
        holder->value = new T(std::forward<Args>(args)...);
        cui_state_on_free(ui.get(), id, &detail::state_free<T>);
    }
    return *holder->value;
}

}

#endif
