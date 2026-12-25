/* Window backdrops: the platform's window, sidebar and popover materials, a
 * blur that follows focus, one that stays when unfocused, and a translucent
 * background. Press 1-7 or click a button to switch. CUI_BACKDROP=... picks
 * one at startup (window, sidebar, popover, blur, blur-always, translucent,
 * none; the Windows names mica, mica-alt, acrylic, acrylic-legacy and
 * transparent are accepted too).
 *
 * On supported Win32 software windows all modes keep the native frame. Press D
 * to switch themes or T to switch title bars on Win32. Set
 * CUI_CUSTOM_TITLE_BAR=1 to start with the app-drawn title bar. Alt+F4 also
 * closes the window when a layered fallback has no caption.
 *
 * The C version of this example is CUI/examples/backdrop.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdlib>
#include <cstring>

namespace {

const char* backdrop_name(cui_window_backdrop backdrop) {
    switch (backdrop) {
    case CUI_BACKDROP_WINDOW: return "Window";
    case CUI_BACKDROP_SIDEBAR: return "Sidebar";
    case CUI_BACKDROP_POPOVER: return "Popover";
    case CUI_BACKDROP_BLUR: return "Blur";
    case CUI_BACKDROP_BLUR_ALWAYS: return "Blur (always)";
    case CUI_BACKDROP_TRANSLUCENT: return "Translucent";
    default: return "Opaque";
    }
}

ccui::ButtonOptions mode_button(cui_window_backdrop current, cui_window_backdrop mode) {
    ccui::ButtonOptions button{};
    button.variant = current == mode ? CUI_BUTTON_PRIMARY : CUI_BUTTON_DEFAULT;
    return button;
}

cui_window_backdrop backdrop_from_env() {
    const char* v = std::getenv("CUI_BACKDROP");
    if (!v) return CUI_BACKDROP_WINDOW;
    if (!std::strcmp(v, "window") || !std::strcmp(v, "mica")) return CUI_BACKDROP_WINDOW;
    if (!std::strcmp(v, "sidebar") || !std::strcmp(v, "mica-alt")) return CUI_BACKDROP_SIDEBAR;
    if (!std::strcmp(v, "popover") || !std::strcmp(v, "acrylic")) return CUI_BACKDROP_POPOVER;
    if (!std::strcmp(v, "blur")) return CUI_BACKDROP_BLUR;
    if (!std::strcmp(v, "blur-always") || !std::strcmp(v, "acrylic-legacy"))
        return CUI_BACKDROP_BLUR_ALWAYS;
    if (!std::strcmp(v, "translucent") || !std::strcmp(v, "transparent"))
        return CUI_BACKDROP_TRANSLUCENT;
    if (!std::strcmp(v, "none")) return CUI_BACKDROP_NONE;
    return CUI_BACKDROP_WINDOW;
}

} // namespace

int main() {
    const cui_window_backdrop requested_start = backdrop_from_env();
    const char* title_bar = std::getenv("CUI_CUSTOM_TITLE_BAR");
    cui_app_desc desc{};
    desc.title = "CUI backdrop";
    desc.width = 540;
    desc.height = 420;
    desc.follow_system_theme = true;
    desc.custom_title_bar = title_bar && !std::strcmp(title_bar, "1");

    ccui::App app(desc, requested_start, 191);
    if (!app) return 1;
    const bool win32 = !std::strcmp(app.backend(), "win32");
    bool caption_unavailable = false;
    float opacity = 191.0f;
    cui_window_backdrop requested = requested_start;

    while (app.frame()) {
        ccui::ContextRef ui = app.ui();
        const cui_window_backdrop current = app.backdrop();   /* can change after the first visible present */
        const bool custom = app.custom_title_bar();
        if (custom) {
            ccui::TitleBarOptions bar{};
            bar.title = "CUI backdrop";
            auto bar_scope = ccui::title_bar(ui, "title", &bar);
        }
        const bool dark = ccui::theme_mode(ui) == CUI_THEME_DARK;
        bool toggle_theme = ccui::key_pressed(ui, CUI_KEY_D);
        bool toggle_caption = win32 && ccui::key_pressed(ui, CUI_KEY_T);
        int next = -1;   /* no selection this frame */
        if (ccui::key_pressed(ui, CUI_KEY_1)) next = CUI_BACKDROP_WINDOW;
        if (ccui::key_pressed(ui, CUI_KEY_2)) next = CUI_BACKDROP_SIDEBAR;
        if (ccui::key_pressed(ui, CUI_KEY_3)) next = CUI_BACKDROP_POPOVER;
        if (ccui::key_pressed(ui, CUI_KEY_4)) next = CUI_BACKDROP_TRANSLUCENT;
        if (ccui::key_pressed(ui, CUI_KEY_5)) next = CUI_BACKDROP_NONE;
        if (ccui::key_pressed(ui, CUI_KEY_6)) next = CUI_BACKDROP_BLUR_ALWAYS;
        if (ccui::key_pressed(ui, CUI_KEY_7)) next = CUI_BACKDROP_BLUR;

        cui_box page{};
        page.pad = 24;
        page.gap = 12;
        page.width = CUI_FILL;
        {
            auto page_scope = ccui::column(ui, page);
            ccui::heading(ui, "Window backdrop", 2);
            ccui::secondary(ui, "The platform material shows through the window's background.");

            cui_box row1{};
            row1.gap = 8;
            {
                auto row1_scope = ccui::row(ui, row1);
                ccui::ButtonOptions opts = mode_button(current, CUI_BACKDROP_WINDOW);
                if (ccui::button(ui, "Window", &opts)) next = CUI_BACKDROP_WINDOW;
                opts = mode_button(current, CUI_BACKDROP_SIDEBAR);
                if (ccui::button(ui, "Sidebar", &opts)) next = CUI_BACKDROP_SIDEBAR;
                opts = mode_button(current, CUI_BACKDROP_POPOVER);
                if (ccui::button(ui, "Popover", &opts)) next = CUI_BACKDROP_POPOVER;
            }

            cui_box row2{};
            row2.gap = 8;
            {
                auto row2_scope = ccui::row(ui, row2);
                ccui::ButtonOptions opts = mode_button(current, CUI_BACKDROP_BLUR);
                if (ccui::button(ui, "Blur", &opts)) next = CUI_BACKDROP_BLUR;
                opts = mode_button(current, CUI_BACKDROP_BLUR_ALWAYS);
                if (ccui::button(ui, "Blur (always)", &opts)) next = CUI_BACKDROP_BLUR_ALWAYS;
                opts = mode_button(current, CUI_BACKDROP_TRANSLUCENT);
                if (ccui::button(ui, "Translucent", &opts)) next = CUI_BACKDROP_TRANSLUCENT;
            }

            cui_box row3{};
            row3.gap = 8;
            {
                auto row3_scope = ccui::row(ui, row3);
                ccui::ButtonOptions opts = mode_button(current, CUI_BACKDROP_NONE);
                if (ccui::button(ui, "Opaque", &opts)) next = CUI_BACKDROP_NONE;
                ccui::ButtonOptions theme{};
                theme.selected = dark;
                theme.tooltip = "Toggle light or dark theme";
                theme.shortcut = "D";
                if (ccui::button(ui, "Dark theme", &theme)) toggle_theme = true;
                if (win32) {
                    ccui::ButtonOptions caption{};
                    caption.selected = custom;
                    caption.tooltip = "Toggle native or custom title bar";
                    caption.shortcut = "T";
                    if (ccui::button(ui, "Custom title bar", &caption)) toggle_caption = true;
                }
            }

            ccui::textf(ui, "Current: %s (press 1-7)", backdrop_name(current));
            if (caption_unavailable)
                ccui::secondary(ui, "The native title bar is unavailable in this mode.");
            if (requested != current)
                ccui::textf(ui, "Requested: %s (not active)", backdrop_name(requested));
            if (current == CUI_BACKDROP_TRANSLUCENT) {
                ccui::SliderOptions slider{};
                slider.format = "%.0f";
                ccui::slider(ui, "Opacity", opacity, 0.0f, 255.0f, &slider);
                app.set_backdrop_opacity(static_cast<std::uint8_t>(opacity));
            }
            if (!custom && (current == CUI_BACKDROP_TRANSLUCENT || current == CUI_BACKDROP_BLUR_ALWAYS))
                ccui::secondary(ui, "Alt+F4 closes the window, including when a fallback has no system title bar.");
        }
        if (toggle_theme) {
            app.follow_system_theme(false);
            ccui::set_theme(ui, dark ? CUI_THEME_LIGHT : CUI_THEME_DARK);
        }
        if (next >= 0) {
            requested = static_cast<cui_window_backdrop>(next);
            (void)app.set_backdrop(requested);
            caption_unavailable = false;
        }
        if (toggle_caption) {
            caption_unavailable = !app.set_custom_title_bar(!custom);
            if (caption_unavailable) ccui::request_redraw(ui);
        }
    }
    return 0;
}
