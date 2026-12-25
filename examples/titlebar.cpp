/* Title bar: a window that draws its own title bar with ccui::title_bar. A
 * sidebar reaches up into the title bar with a segment of its own, and the
 * main segment beside it holds navigation, a search field, actions and the
 * window buttons. The panel button hides the sidebar, and its segment with it.
 * --system-frame keeps the system's title bar (the same bars, without window
 * buttons), --fixed-size makes the window not resizable and --software draws
 * with the software renderer.
 *
 * The C version of this example is CUI/examples/titlebar.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdio>
#include <cstring>

namespace {

struct app_state {
    char query[96] = {};
    int page = 0;
    bool sidebar = false;
    bool own_frame = false;   /* the app's bars move the window: Windows with custom_title_bar */
};

const char* const pages[] = {"Home", "Inbox", "Starred"};
const char* const page_icons[] = {CUI_ICON_HOUSE, CUI_ICON_INBOX, CUI_ICON_STAR};

/* Shows or hides the sidebar: in the sidebar's segment while it is open, in the
 * main one while it is not. */
void sidebar_button(ccui::ContextRef ui, app_state* d) {
    ccui::ButtonOptions opts{};
    opts.size = CUI_SIZE_SM;
    opts.tooltip = d->sidebar ? "Hide sidebar" : "Show sidebar";
    if (ccui::icon_button(ui, CUI_ICON_PANEL_LEFT, &opts)) d->sidebar = !d->sidebar;
}

void sidebar(ccui::ContextRef ui, app_state* d) {
    cui_box side{};
    side.width = CUI_PX(220);
    side.height = CUI_FILL;
    side.bg = CUI_COLOR_SURFACE_MUTED;
    {
        auto side_scope = ccui::column(ui, side);
        ccui::TitleBarOptions bar{};
        bar.icon = CUI_ICON_SQUARE_TERMINAL;
        bar.title = "Workspace";
        bar.no_window_buttons = true;
        bar.no_border = true;
        {
            auto bar_scope = ccui::title_bar(ui, "side", &bar);
            ccui::spacer(ui);
            sidebar_button(ui, d);
        }
        cui_box nav{};
        nav.pad = 8;
        nav.gap = 2;
        {
            auto nav_scope = ccui::column(ui, nav);
            for (int i = 0; i < 3; i++) {
                ccui::NavOptions item{};
                item.icon = page_icons[i];
                item.selected = d->page == i;
                if (ccui::nav_item(ui, pages[i], &item)) d->page = i;
            }
        }
    }
    ccui::separator(ui);
}

void frame(ccui::ContextRef ui, void* user) {
    app_state* d = static_cast<app_state*>(user);
    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    {
        auto root_scope = ccui::row(ui, root);
        if (d->sidebar) sidebar(ui, d);
        cui_box content{};
        content.width = CUI_FILL;
        content.height = CUI_FILL;
        {
            auto content_scope = ccui::column(ui, content);
            /* the icon and the title move into the sidebar's segment while it is open */
            ccui::TitleBarOptions bar{};
            bar.icon = d->sidebar ? nullptr : CUI_ICON_SQUARE_TERMINAL;
            bar.title = d->sidebar ? nullptr : "Workspace";
            {
                auto bar_scope = ccui::title_bar(ui, "title", &bar);
                if (!d->sidebar) sidebar_button(ui, d);

                ccui::ButtonOptions back{};
                back.size = CUI_SIZE_SM;
                back.tooltip = "Back";
                back.disabled = d->page == 0;
                if (ccui::icon_button(ui, CUI_ICON_ARROW_LEFT, &back)) d->page--;

                ccui::ButtonOptions forward{};
                forward.size = CUI_SIZE_SM;
                forward.tooltip = "Forward";
                forward.disabled = d->page == 2;
                if (ccui::icon_button(ui, CUI_ICON_ARROW_RIGHT, &forward)) d->page++;

                ccui::spacer(ui);
                ccui::InputOptions find{};
                find.placeholder = "Search";
                find.size = CUI_SIZE_SM;
                find.width = CUI_PX(280);
                ccui::search(ui, "find", d->query, sizeof d->query, &find);
                ccui::spacer(ui);

                const bool dark = ccui::theme_mode(ui) == CUI_THEME_DARK;
                ccui::ButtonOptions theme{};
                theme.size = CUI_SIZE_SM;
                theme.tooltip = "Switch theme";
                if (ccui::icon_button(ui, dark ? CUI_ICON_SUN : CUI_ICON_MOON, &theme))
                    ccui::set_theme(ui, dark ? CUI_THEME_LIGHT : CUI_THEME_DARK);
            }
            cui_box page{};
            page.pad = 24;
            page.gap = 8;
            {
                auto page_scope = ccui::column(ui, page);
                ccui::TextOptions title{};
                title.size = 22;
                title.font = CUI_FONT_MEDIUM;
                ccui::text(ui, pages[d->page], &title);
                const char* hint = d->own_frame
                                       ? "Drag the empty part of either title bar segment to move the window."
                                       : "The system draws the title bar here, and these bars show without "
                                         "window buttons.";
                ccui::TextOptions hint_opts{};
                hint_opts.color = CUI_COLOR_TEXT_MUTED;
                ccui::text(ui, d->query[0] ? d->query : hint, &hint_opts);
            }
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    cui_app_desc desc{};
    desc.title = "Title bar";
    desc.width = 960;
    desc.height = 520;
    desc.min_width = 640;
    desc.custom_title_bar = true;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--system-frame") == 0) desc.custom_title_bar = false;
        if (std::strcmp(argv[i], "--fixed-size") == 0) desc.fixed_size = true;
        if (std::strcmp(argv[i], "--software") == 0) desc.renderer = CUI_RENDERER_SOFTWARE;
    }
    app_state d;
    d.sidebar = true;
    d.own_frame = desc.custom_title_bar && std::strcmp(cui_app_backend(nullptr), "win32") == 0;
    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, &d); });
}
