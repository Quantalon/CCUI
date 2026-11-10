/* Issue tracker: grouped issue list, custom status and priority glyphs,
 * a detail pane with properties and activity. Dark by default. Narrower
 * windows open the detail in a sheet, and a phone keeps the sidebar in a
 * drawer.
 *
 * The CCUI port of CUI/examples/tracker.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cmath>
#include <cstdio>

namespace {

enum { ST_BACKLOG, ST_TODO, ST_PROGRESS, ST_REVIEW, ST_DONE, ST_COUNT };
enum { PRI_NONE, PRI_LOW, PRI_MEDIUM, PRI_HIGH, PRI_URGENT };

struct Issue {
    const char* key;
    const char* title;
    const char* assignee;
    const char* date;
    int status;
    int priority;
    const char* labels[2];
    cui_tone label_tones[2];
};

Issue issues[] = {
    {"ENG-214", "Text input drops the last character on fast typing", "Maya Okafor", "Nov 6",
     ST_PROGRESS, PRI_URGENT, {"Bug", "Input"}, {CUI_TONE_DANGER, CUI_TONE_NEUTRAL}},
    {"ENG-209", "Spring animations for popover placement flips", "Jonas Berg", "Nov 8",
     ST_PROGRESS, PRI_HIGH, {"Motion", nullptr}, {CUI_TONE_VIOLET, CUI_TONE_NEUTRAL}},
    {"ENG-205", "Software renderer: SIMD path for text quads", "Lena Fischer", "Nov 12",
     ST_PROGRESS, PRI_MEDIUM, {"Perf", nullptr}, {CUI_TONE_TEAL, CUI_TONE_NEUTRAL}},
    {"ENG-198", "Keyboard navigation for the color picker", "Priya Nair", "Nov 7",
     ST_REVIEW, PRI_HIGH, {"A11y", "Input"}, {CUI_TONE_INFO, CUI_TONE_NEUTRAL}},
    {"ENG-196", "Wayland backend through libdecor", "Tomas Rivera", "Nov 9",
     ST_REVIEW, PRI_MEDIUM, {"Platform", nullptr}, {CUI_TONE_ROSE, CUI_TONE_NEUTRAL}},
    {"ENG-221", "Inline IME composition on macOS", "Aiko Tanaka", "Nov 14",
     ST_TODO, PRI_HIGH, {"Platform", "Input"}, {CUI_TONE_ROSE, CUI_TONE_NEUTRAL}},
    {"ENG-219", "Virtual table with sticky header", "Sam Whitfield", "Nov 18",
     ST_TODO, PRI_MEDIUM, {"Data", nullptr}, {CUI_TONE_TEAL, CUI_TONE_NEUTRAL}},
    {"ENG-217", "Docs: theming cookbook", "Maya Okafor", "Nov 20",
     ST_TODO, PRI_LOW, {"Docs", nullptr}, {CUI_TONE_NEUTRAL, CUI_TONE_NEUTRAL}},
    {"ENG-188", "Ship 1.0 release notes", "Jonas Berg", "Nov 1",
     ST_DONE, PRI_MEDIUM, {"Docs", nullptr}, {CUI_TONE_NEUTRAL, CUI_TONE_NEUTRAL}},
    {"ENG-185", "Gliding highlight in segmented controls", "Priya Nair", "Oct 30",
     ST_DONE, PRI_LOW, {"Motion", nullptr}, {CUI_TONE_VIOLET, CUI_TONE_NEUTRAL}},
};
constexpr int kIssueCount = static_cast<int>(sizeof issues / sizeof issues[0]);

const char* status_names[ST_COUNT] = {"Backlog", "Todo", "In progress", "In review", "Done"};
const char* priority_names[] = {"No priority", "Low", "Medium", "High", "Urgent"};

struct AppState {
    int nav = 0;
    int team = 0;
    int tab = 0;
    int selected = 0;
    bool collapsed[ST_COUNT] = {};
    bool palette = false;
    char comment[256] = {};
    bool subscribed = false;
    int panes = 0;              /* 3, 2 or 1, from the window width */
    bool drawer = false;        /* the sidebar when it does not fit */
    bool sheet = false;         /* the detail when it does not fit */
};

/* --- custom glyphs ------------------------------------------------------ */

struct StatusGlyph {
    int status;
};

void paint_status(cui_ctx* ui, cui_rect r, void* user) {
    auto* g = static_cast<StatusGlyph*>(user);
    const cui_vec2 c{r.x + r.w / 2, r.y + r.h / 2};
    const float rad = 6.5f;
    const cui_color muted = cui_token_color(ui, CUI_TOKEN_TEXT_MUTED);
    const cui_color warn = cui_token_color(ui, CUI_TOKEN_WARNING);
    const cui_color ok = cui_token_color(ui, CUI_TOKEN_SUCCESS);
    const cui_color accent = cui_token_color(ui, CUI_TOKEN_ACCENT);
    const float tau = 6.2831853f;
    switch (g->status) {
    case ST_BACKLOG:   /* dashed ring */
        for (int i = 0; i < 8; i++)
            cui_draw_arc(ui, c, rad, tau * i / 8 + 0.12f, tau * (i + 1) / 8 - 0.12f, 1.5f, muted);
        break;
    case ST_TODO:
        cui_draw_arc(ui, c, rad, 0.0f, tau, 1.5f, cui_token_color(ui, CUI_TOKEN_TEXT_SECONDARY));
        break;
    case ST_PROGRESS:  /* ring with a half pie */
    case ST_REVIEW: {
        const cui_color col = g->status == ST_PROGRESS ? warn : accent;
        const float frac = g->status == ST_PROGRESS ? 0.5f : 0.75f;
        cui_draw_arc(ui, c, rad, 0.0f, tau, 1.5f, col);
        cui_vec2 pts[34];
        int n = 0;
        pts[n++] = c;
        for (int i = 0; i <= 32; i++) {
            const float a = -tau / 4 + tau * frac * i / 32;
            pts[n++] = cui_vec2{c.x + std::cos(a) * (rad - 3.0f), c.y + std::sin(a) * (rad - 3.0f)};
        }
        /* the pie is not convex for frac > 0.5: draw it as two halves */
        if (frac <= 0.5f) {
            cui_draw_polygon(ui, pts, n, col);
        } else {
            cui_draw_polygon(ui, pts, 18, col);
            cui_vec2 rest[18];
            rest[0] = c;
            for (int i = 0; i < 17; i++) rest[i + 1] = pts[17 + i];
            cui_draw_polygon(ui, rest, 18, col);
        }
        break;
    }
    case ST_DONE:
        cui_draw_circle(ui, c, rad + 0.75f, accent);
        cui_draw_icon(ui, CUI_ICON_CHECK, r, 10.0f,
                      cui_token_color(ui, CUI_TOKEN_ACCENT_FOREGROUND));
        (void)ok;
        break;
    }
}

void status_icon(ccui::ContextRef ui, const char* id, int status) {
    StatusGlyph g{status};
    cui_canvas(ui.get(), id, CUI_PX(16), CUI_PX(16), paint_status, &g, sizeof g);
}

struct PriorityGlyph {
    int priority;
};

void paint_priority(cui_ctx* ui, cui_rect r, void* user) {
    auto* g = static_cast<PriorityGlyph*>(user);
    const cui_color on = cui_token_color(ui, CUI_TOKEN_TEXT_SECONDARY);
    const cui_color off = cui_alpha(on, 0.3f);
    if (g->priority == PRI_URGENT) {
        const cui_rect b{r.x + 1.0f, r.y + 1.0f, r.w - 2.0f, r.h - 2.0f};
        cui_draw_rect(ui, b, CUI_CORNERS(3.5f), cui_token_color(ui, CUI_TOKEN_WARNING));
        cui_draw_rect(ui, cui_rect{b.x + b.w / 2 - 0.9f, b.y + 3.0f, 1.8f, 5.5f},
                      CUI_CORNERS(0.9f), CUI_RGB(0x1a1a1a));
        cui_draw_rect(ui, cui_rect{b.x + b.w / 2 - 0.9f, b.y + b.h - 4.6f, 1.8f, 1.8f},
                      CUI_CORNERS(0.9f), CUI_RGB(0x1a1a1a));
        return;
    }
    if (g->priority == PRI_NONE) {
        for (int i = 0; i < 3; i++)
            cui_draw_rect(ui,
                          cui_rect{r.x + 2.0f + i * 4.5f, r.y + r.h / 2 - 0.75f, 3.0f, 1.5f},
                          CUI_CORNERS(0.75f), off);
        return;
    }
    for (int i = 0; i < 3; i++) {
        const float h = 4.0f + i * 3.5f;
        cui_draw_rect(ui, cui_rect{r.x + 2.0f + i * 4.5f, r.y + r.h - 2.0f - h, 3.0f, h},
                      CUI_CORNERS(1.0f), i < g->priority ? on : off);
    }
}

void priority_icon(ccui::ContextRef ui, const char* id, int priority) {
    PriorityGlyph g{priority};
    cui_canvas(ui.get(), id, CUI_PX(16), CUI_PX(16), paint_priority, &g, sizeof g);
}

/* A full-width hover/selection background behind a row of components. */
struct RowBg {
    bool hovered;
    bool selected;
    float radius;
};

void paint_row(cui_ctx* ui, cui_rect r, void* user) {
    auto* b = static_cast<RowBg*>(user);
    if (b->selected)
        cui_draw_rect(ui, r, CUI_CORNERS(b->radius), cui_token_color(ui, CUI_TOKEN_ACTIVE));
    else if (b->hovered)
        cui_draw_rect(ui, r, CUI_CORNERS(b->radius), cui_token_color(ui, CUI_TOKEN_HOVER));
}

bool row_background(ccui::ContextRef ui, const char* id, bool selected, float radius) {
    bool& hover = ccui::state<bool>(ui, ccui::make_id(ui, id));
    RowBg b{};
    b.hovered = hover;
    b.selected = selected;
    b.radius = radius;
    const cui_canvas_result res =
        cui_canvas(ui.get(), id, CUI_FILL, CUI_FILL, paint_row, &b, sizeof b);
    hover = res.hovered;
    return res.clicked;
}

/* Defined in the C example, and unused there too. */
[[maybe_unused]] void team_dot(ccui::ContextRef ui, cui_color c) {
    cui_box opts{};
    opts.width = CUI_PX(16);
    opts.height = CUI_PX(16);
    opts.radius = 5.0f;
    opts.bg = c;
    opts.dir = CUI_STACK;
    opts.align = CUI_ALIGN_CENTER;
    opts.justify = CUI_JUSTIFY_CENTER;
    auto scope = ccui::box(ui, opts);
}

/* --- panes -------------------------------------------------------------- */

void sidebar(ccui::ContextRef ui, AppState& s, bool drawer) {
    cui_box root{};
    root.width = drawer ? CUI_FILL : CUI_PX(240);
    root.height = CUI_FILL;
    root.bg = drawer ? CUI_TRANSPARENT : CUI_COLOR_SURFACE_MUTED;
    root.pad = drawer ? 0.0f : 12.0f;
    root.gap = 2.0f;
    {
        auto root_scope = ccui::column(ui, root);

        cui_box header{};
        header.gap = 10.0f;
        header.pad_x = 6.0f;
        header.pad_top = 4.0f;
        header.pad_bottom = 12.0f;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            cui_box logo{};
            logo.width = CUI_PX(26);
            logo.height = CUI_PX(26);
            logo.radius = 8.0f;
            logo.bg = CUI_COLOR_ACCENT;
            logo.dir = CUI_STACK;
            logo.align = CUI_ALIGN_CENTER;
            logo.justify = CUI_JUSTIFY_CENTER;
            {
                auto logo_scope = ccui::box(ui, logo);
                ccui::icon(ui, CUI_ICON_TARGET, 16.0f, CUI_COLOR_ACCENT_FOREGROUND);
            }

            ccui::TextOptions brand{};
            brand.font = CUI_FONT_MEDIUM;
            brand.size = 15.0f;
            brand.width = CUI_FILL;
            brand.nowrap = true;
            ccui::text(ui, "Orbit", &brand);

            ccui::ButtonOptions new_issue{};
            new_issue.size = CUI_SIZE_SM;
            new_issue.tooltip = "New issue";
            ccui::icon_button(ui, CUI_ICON_SQUARE_PEN, &new_issue);
        }

        static const char* main_items[] = {"Inbox", "My issues", "Views"};
        static const char* main_icons[] = {CUI_ICON_INBOX, CUI_ICON_CIRCLE_USER, CUI_ICON_LAYERS};
        static const char* main_badges[] = {"4", nullptr, nullptr};
        for (int i = 0; i < 3; i++) {
            ccui::NavOptions item{};
            item.icon = main_icons[i];
            item.badge = main_badges[i];
            item.selected = s.nav == i;
            item.group = "nav";
            if (ccui::nav_item(ui, main_items[i], &item)) {
                s.nav = i;
                s.drawer = false;
            }
        }

        {
            cui_box space{};
            space.height = CUI_PX(12);
            auto space_scope = ccui::box(ui, space);
        }
        ccui::nav_section(ui, "Workspace");

        static const char* ws_items[] = {"Projects", "Cycles", "Roadmap"};
        static const char* ws_icons[] = {CUI_ICON_BOX, CUI_ICON_REFRESH_CW, CUI_ICON_MAP_PIN};
        for (int i = 0; i < 3; i++) {
            ccui::NavOptions item{};
            item.icon = ws_icons[i];
            item.selected = s.nav == 3 + i;
            item.group = "nav";
            if (ccui::nav_item(ui, ws_items[i], &item)) s.nav = 3 + i;
        }

        {
            cui_box space{};
            space.height = CUI_PX(12);
            auto space_scope = ccui::box(ui, space);
        }
        ccui::nav_section(ui, "Teams");

        static const char* teams[] = {"Engine", "Design", "Platform"};
        static const char* team_icons[] = {CUI_ICON_CPU, CUI_ICON_PALETTE, CUI_ICON_SERVER};
        for (int i = 0; i < 3; i++) {
            ccui::NavOptions item{};
            item.icon = team_icons[i];
            item.selected = s.nav == 6 + i;
            item.group = "nav";
            if (ccui::nav_item(ui, teams[i], &item)) s.nav = 6 + i;
        }

        ccui::spacer(ui);

        cui_card_opts card{};
        card.pad = 14.0f;
        card.gap = 10.0f;
        card.muted = false;
        {
            auto card_scope = ccui::card(ui, card);

            cui_box cycle_row{};
            cycle_row.gap = 8.0f;
            cycle_row.align = CUI_ALIGN_CENTER;
            {
                auto cycle_scope = ccui::row(ui, cycle_row);
                ccui::icon(ui, CUI_ICON_ZAP, 14.0f, CUI_COLOR_ACCENT);

                ccui::TextOptions cycle{};
                cycle.font = CUI_FONT_MEDIUM;
                cycle.size = 13.0f;
                cycle.width = CUI_FILL;
                ccui::text(ui, "Cycle 24", &cycle);

                ccui::TextOptions left{};
                left.size = 12.0f;
                left.color = CUI_COLOR_TEXT_MUTED;
                ccui::text(ui, "6 days left", &left);
            }

            ccui::ProgressOptions progress{};
            progress.height = 6.0f;
            ccui::progress(ui, 0.64f, &progress);

            ccui::TextOptions done{};
            done.size = 12.0f;
            done.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui, "32 of 50 issues done", &done);
        }

        {
            cui_box space{};
            space.height = CUI_PX(8);
            auto space_scope = ccui::box(ui, space);
        }

        cui_box account{};
        account.gap = 10.0f;
        account.pad_x = 6.0f;
        account.pad_y = 4.0f;
        account.align = CUI_ALIGN_CENTER;
        {
            auto account_scope = ccui::row(ui, account);

            ccui::AvatarOptions avatar{};
            avatar.size = 28.0f;
            avatar.status = "online";
            ccui::avatar(ui, "Maya Okafor", &avatar);

            cui_box names{};
            names.gap = 0.0f;
            names.width = CUI_FILL;
            {
                auto names_scope = ccui::column(ui, names);

                ccui::TextOptions name{};
                name.font = CUI_FONT_MEDIUM;
                name.size = 13.0f;
                name.nowrap = true;
                ccui::text(ui, "Maya Okafor", &name);

                ccui::TextOptions email{};
                email.size = 12.0f;
                email.color = CUI_COLOR_TEXT_MUTED;
                email.nowrap = true;
                ccui::text(ui, "maya@orbit.dev", &email);
            }

            ccui::ButtonOptions settings{};
            settings.size = CUI_SIZE_SM;
            settings.tooltip = "Settings";
            ccui::icon_button(ui, CUI_ICON_SETTINGS, &settings);
        }
    }
}

void issue_row(ccui::ContextRef ui, AppState& s, int i) {
    const Issue* it = &issues[i];
    auto id = ccui::id_scope(ui, i);

    cui_box outer{};
    outer.dir = CUI_STACK;
    outer.width = CUI_FILL;
    outer.height = CUI_PX(44);
    {
        auto outer_scope = ccui::box(ui, outer);
        if (row_background(ui, "bg", s.selected == i, 8.0f)) {
            s.selected = i;
            s.sheet = s.panes < 3;
        }

        cui_box line{};
        line.width = CUI_FILL;
        line.height = CUI_FILL;
        line.pad_x = 12.0f;
        line.gap = 12.0f;
        line.align = CUI_ALIGN_CENTER;
        {
            auto line_scope = ccui::row(ui, line);

            priority_icon(ui, "prio", it->priority);

            ccui::TextOptions key_text{};
            key_text.font = CUI_FONT_MONO;
            key_text.size = 12.0f;
            key_text.color = CUI_COLOR_TEXT_MUTED;
            key_text.width = CUI_PX(62);
            key_text.nowrap = true;
            ccui::text(ui, it->key, &key_text);

            status_icon(ui, "status", it->status);

            ccui::TextOptions title{};
            title.width = CUI_FILL;
            title.nowrap = true;
            ccui::text(ui, it->title, &title);

            if (s.panes > 1) {   /* a phone keeps the title, the status and who has it */
                for (int l = 0; l < 2; l++) {
                    if (it->labels[l]) {
                        ccui::BadgeOptions badge{};
                        badge.tone = it->label_tones[l];
                        ccui::badge(ui, it->labels[l], &badge);
                    }
                }

                ccui::TextOptions date{};
                date.size = 12.0f;
                date.color = CUI_COLOR_TEXT_MUTED;
                date.width = CUI_PX(46);
                date.align = CUI_TEXT_RIGHT;
                date.nowrap = true;
                ccui::text(ui, it->date, &date);
            }

            ccui::AvatarOptions avatar{};
            avatar.size = 22.0f;
            ccui::avatar(ui, it->assignee, &avatar);
        }
    }
}

void issue_list(ccui::ContextRef ui, AppState& s) {
    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    {
        auto root_scope = ccui::column(ui, root);

        const bool phone = s.panes == 1;

        cui_box header{};
        header.width = CUI_FILL;
        header.pad_x = phone ? 12.0f : 24.0f;
        header.pad_y = 14.0f;
        header.gap = phone ? 6.0f : 12.0f;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            ccui::ButtonOptions menu{};
            menu.tooltip = "Menu";
            if (phone && ccui::icon_button(ui, CUI_ICON_MENU, &menu)) s.drawer = true;

            static const char* crumbs[] = {"Engine", "Issues"};
            ccui::breadcrumb(ui, crumbs, 2);
            ccui::spacer(ui);

            if (phone) {
                ccui::ButtonOptions filter{};
                filter.tooltip = "Filter";
                ccui::icon_button(ui, CUI_ICON_FILTER, &filter);

                ccui::ButtonOptions add{};
                add.variant = CUI_BUTTON_PRIMARY;
                add.size = CUI_SIZE_SM;
                add.tooltip = "New issue";
                ccui::icon_button(ui, CUI_ICON_PLUS, &add);
            } else {
                ccui::ButtonOptions filter{};
                filter.icon = CUI_ICON_FILTER;
                filter.size = CUI_SIZE_SM;
                filter.variant = CUI_BUTTON_GHOST;
                ccui::button(ui, "Filter", &filter);

                ccui::ButtonOptions display{};
                display.icon = CUI_ICON_SLIDERS_HORIZONTAL;
                display.size = CUI_SIZE_SM;
                display.variant = CUI_BUTTON_GHOST;
                ccui::button(ui, "Display", &display);

                ccui::ButtonOptions add{};
                add.icon = CUI_ICON_PLUS;
                add.size = CUI_SIZE_SM;
                add.variant = CUI_BUTTON_PRIMARY;
                ccui::button(ui, "New issue", &add);
            }
        }

        cui_box views_row{};
        views_row.width = CUI_FILL;
        views_row.pad_x = phone ? 12.0f : 24.0f;
        views_row.pad_bottom = 12.0f;
        views_row.align = CUI_ALIGN_CENTER;
        {
            auto views_scope = ccui::row(ui, views_row);

            static const char* views[] = {"All issues", "Active", "Backlog"};
            ccui::TabsOptions tabs{};
            tabs.variant = CUI_TABS_PILL;
            ccui::tabs(ui, "views", views, 3, s.tab, &tabs);

            ccui::spacer(ui);

            static const char* people[] = {"Maya Okafor", "Jonas Berg", "Priya Nair",
                                           "Lena Fischer", "Aiko Tanaka"};
            ccui::avatar_group(ui, people, 5, 4, 24.0f);
        }

        ccui::separator(ui);

        cui_scroll_opts list{};
        list.id = "issues";
        list.pad = phone ? 4.0f : 12.0f;
        list.gap = 2.0f;
        list.fade_edges = true;
        {
            auto list_scope = ccui::scroll(ui, list);

            static const int order[] = {ST_PROGRESS, ST_REVIEW, ST_TODO, ST_DONE};
            for (int g = 0; g < 4; g++) {
                const int st = order[g];
                int count = 0;
                for (int i = 0; i < kIssueCount; i++) count += issues[i].status == st;

                {
                    auto group_id = ccui::id_scope(ui, 100 + st);

                    cui_box group{};
                    group.width = CUI_FILL;
                    group.pad_x = 12.0f;
                    group.pad_top = g ? 14.0f : 4.0f;
                    group.pad_bottom = 6.0f;
                    group.gap = 10.0f;
                    group.align = CUI_ALIGN_CENTER;
                    {
                        auto group_scope = ccui::row(ui, group);

                        status_icon(ui, "group", st);

                        ccui::TextOptions name{};
                        name.font = CUI_FONT_MEDIUM;
                        name.size = 13.0f;
                        name.nowrap = true;
                        ccui::text(ui, status_names[st], &name);

                        char n[8];
                        std::snprintf(n, sizeof n, "%d", count);

                        ccui::TextOptions amount{};
                        amount.size = 13.0f;
                        amount.color = CUI_COLOR_TEXT_MUTED;
                        ccui::text(ui, n, &amount);

                        ccui::spacer(ui);

                        ccui::ButtonOptions add{};
                        add.size = CUI_SIZE_SM;
                        add.tooltip = "Add issue";
                        ccui::icon_button(ui, CUI_ICON_PLUS, &add);
                    }
                }

                for (int i = 0; i < kIssueCount; i++)
                    if (issues[i].status == st) issue_row(ui, s, i);
            }
        }
    }
}

void property(ccui::ContextRef ui, const char* name) {
    ccui::TextOptions text{};
    text.size = 13.0f;
    text.color = CUI_COLOR_TEXT_SECONDARY;
    text.width = CUI_PX(96);
    text.nowrap = true;
    ccui::text(ui, name, &text);
}

void detail(ccui::ContextRef ui, AppState& s, bool in_sheet) {
    const Issue* it = &issues[s.selected];

    cui_box root{};
    root.width = in_sheet ? CUI_FILL : CUI_PX(380);
    root.height = CUI_FILL;
    root.bg = in_sheet ? CUI_TRANSPARENT : CUI_COLOR_SURFACE;
    {
        auto root_scope = ccui::column(ui, root);

        if (!in_sheet) {
            cui_box header{};
            header.width = CUI_FILL;
            header.pad_x = 20.0f;
            header.pad_y = 14.0f;
            header.gap = 6.0f;
            header.align = CUI_ALIGN_CENTER;
            {
                auto header_scope = ccui::row(ui, header);

                ccui::TextOptions key_text{};
                key_text.font = CUI_FONT_MONO;
                key_text.size = 12.0f;
                key_text.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, it->key, &key_text);

                ccui::copy_button(ui, "copy", it->key);
                ccui::spacer(ui);

                ccui::ButtonOptions bell{};
                bell.size = CUI_SIZE_SM;
                bell.tooltip = s.subscribed ? "Unsubscribe" : "Subscribe";
                if (ccui::icon_button(ui, CUI_ICON_BELL, &bell)) s.subscribed = !s.subscribed;

                ccui::MenuOptions more{};
                more.icon = CUI_ICON_ELLIPSIS;
                more.icon_only = true;
                more.variant = CUI_BUTTON_GHOST;
                more.placement = CUI_PLACE_BOTTOM_END;
                auto menu_scope = ccui::menu(ui, "More", more);
                if (menu_scope) {
                    ccui::MenuItemOptions item{};
                    item.icon = CUI_ICON_LINK;
                    item.shortcut = "Ctrl L";
                    ccui::menu_item(ui, "Copy link", &item);

                    item = ccui::MenuItemOptions{};
                    item.icon = CUI_ICON_COPY;
                    ccui::menu_item(ui, "Duplicate", &item);

                    ccui::menu_separator(ui);

                    item = ccui::MenuItemOptions{};
                    item.icon = CUI_ICON_TRASH_2;
                    item.danger = true;
                    ccui::menu_item(ui, "Delete issue", &item);
                }
            }

            ccui::separator(ui);
        }

        cui_scroll_opts body_scroll{};
        body_scroll.id = "detail";
        body_scroll.pad = in_sheet ? 0.0f : 20.0f;
        body_scroll.gap = 18.0f;
        body_scroll.fade_edges = true;
        {
            auto body_scope = ccui::scroll(ui, body_scroll);

            ccui::TextOptions title_text{};
            title_text.font = CUI_FONT_DISPLAY;
            title_text.size = 20.0f;
            title_text.line_height = 1.3f;
            ccui::text(ui, it->title, &title_text);

            ccui::TextOptions description{};
            description.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui,
                       "Typing quickly into a focused field sometimes loses the final keystroke "
                       "when the frame that receives it also changes focus. Repro: type and press "
                       "Tab in the same frame.",
                       &description);

            ccui::TextOptions value{};
            value.size = 13.0f;

            cui_box props{};
            props.gap = 12.0f;
            props.width = CUI_FILL;
            {
                auto props_scope = ccui::column(ui, props);

                cui_box status_row{};
                status_row.gap = 8.0f;
                status_row.align = CUI_ALIGN_CENTER;
                {
                    auto row_scope = ccui::row(ui, status_row);
                    property(ui, "Status");
                    status_icon(ui, "d-status", it->status);
                    ccui::text(ui, status_names[it->status], &value);
                }

                {
                    cui_box priority_row{};
                    priority_row.gap = 8.0f;
                    priority_row.align = CUI_ALIGN_CENTER;
                    {
                        auto row_scope = ccui::row(ui, priority_row);
                        property(ui, "Priority");
                        priority_icon(ui, "d-prio", it->priority);
                        ccui::text(ui, priority_names[it->priority], &value);
                    }
                }

                {
                    cui_box assignee_row{};
                    assignee_row.gap = 8.0f;
                    assignee_row.align = CUI_ALIGN_CENTER;
                    {
                        auto row_scope = ccui::row(ui, assignee_row);
                        property(ui, "Assignee");

                        ccui::AvatarOptions avatar{};
                        avatar.size = 20.0f;
                        ccui::avatar(ui, it->assignee, &avatar);

                        ccui::text(ui, it->assignee, &value);
                    }
                }

                {
                    cui_box labels_row{};
                    labels_row.gap = 6.0f;
                    labels_row.align = CUI_ALIGN_CENTER;
                    {
                        auto row_scope = ccui::row(ui, labels_row);
                        property(ui, "Labels");
                        for (int l = 0; l < 2; l++) {
                            if (it->labels[l]) {
                                ccui::BadgeOptions badge{};
                                badge.tone = it->label_tones[l];
                                ccui::badge(ui, it->labels[l], &badge);
                            }
                        }
                    }
                }

                {
                    cui_box cycle_row{};
                    cycle_row.gap = 8.0f;
                    cycle_row.align = CUI_ALIGN_CENTER;
                    {
                        auto row_scope = ccui::row(ui, cycle_row);
                        property(ui, "Cycle");
                        ccui::icon(ui, CUI_ICON_REFRESH_CW, 14.0f, CUI_COLOR_TEXT_SECONDARY);
                        ccui::text(ui, "Cycle 24", &value);
                    }
                }

                {
                    cui_box due_row{};
                    due_row.gap = 8.0f;
                    due_row.align = CUI_ALIGN_CENTER;
                    {
                        auto row_scope = ccui::row(ui, due_row);
                        property(ui, "Due date");
                        ccui::icon(ui, CUI_ICON_CALENDAR, 14.0f, CUI_COLOR_TEXT_SECONDARY);
                        ccui::text(ui, it->date, &value);
                    }
                }
            }

            ccui::separator(ui);
            ccui::label(ui, "Activity");

            cui_box activity{};
            activity.gap = 0.0f;
            activity.width = CUI_FILL;
            {
                auto activity_scope = ccui::column(ui, activity);

                ccui::TimelineOptions moved{};
                moved.time = "2h ago";
                moved.icon = CUI_ICON_ARROW_RIGHT;
                moved.tone = CUI_TONE_WARNING;
                ccui::timeline_item(ui, "Maya moved this to In progress", &moved);

                ccui::TimelineOptions linked{};
                linked.time = "5h ago";
                linked.icon = CUI_ICON_GIT_BRANCH;
                linked.tone = CUI_TONE_ACCENT;
                linked.description = "Keep pending text across focus changes";
                ccui::timeline_item(ui, "Jonas linked a pull request", &linked);

                ccui::TimelineOptions urgent{};
                urgent.time = "Yesterday";
                urgent.icon = CUI_ICON_CIRCLE_ALERT;
                urgent.tone = CUI_TONE_WARNING;
                ccui::timeline_item(ui, "Priya set the priority to Urgent", &urgent);

                ccui::TimelineOptions created{};
                created.time = "Nov 2";
                created.icon = CUI_ICON_PLUS;
                created.last = true;
                ccui::timeline_item(ui, "Issue created", &created);
            }
        }

        ccui::separator(ui);

        cui_box footer{};
        footer.width = CUI_FILL;
        footer.pad = in_sheet ? 0.0f : 16.0f;
        footer.pad_top = 16.0f;
        footer.gap = 8.0f;
        footer.align = CUI_ALIGN_CENTER;
        {
            auto footer_scope = ccui::row(ui, footer);

            ccui::InputOptions comment{};
            comment.placeholder = "Leave a comment";
            comment.width = CUI_FILL;
            ccui::input(ui, "comment", s.comment, &comment);

            ccui::ButtonOptions send{};
            send.variant = CUI_BUTTON_PRIMARY;
            send.tooltip = "Send";
            ccui::icon_button(ui, CUI_ICON_SEND, &send);
        }
    }
}

const cui_command kCommands[] = {
    {"Create issue", CUI_ICON_PLUS, "Issues", "C"},
    {"Assign to me", CUI_ICON_USER, "Issues", "I"},
    {"Change status", CUI_ICON_CIRCLE_DOT, "Issues", "S"},
    {"Go to inbox", CUI_ICON_INBOX, "Navigation", "G I"},
    {"Go to cycles", CUI_ICON_REFRESH_CW, "Navigation", "G C"},
};
constexpr int kCommandCount = static_cast<int>(sizeof kCommands / sizeof kCommands[0]);

void frame(ccui::ContextRef ui, AppState& s) {
    if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_K)) s.palette = true;
    const float vw = ccui::viewport_size(ui).x;
    s.panes = vw < 760 ? 1 : vw < 1200 ? 2 : 3;
    if (s.panes > 1) s.drawer = false;
    if (s.panes == 3) s.sheet = false;

    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    root.align = CUI_ALIGN_STRETCH;
    root.bg = CUI_COLOR_BACKGROUND;
    {
        auto root_scope = ccui::row(ui, root);
        if (s.panes > 1) {
            sidebar(ui, s, false);
            ccui::separator(ui);
        }
        issue_list(ui, s);
        if (s.panes == 3) {
            ccui::separator(ui);
            detail(ui, s, false);
        }
    }

    ccui::SheetOptions drawer{};
    drawer.side = CUI_SIDE_LEFT;
    drawer.size = 280.0f;
    {
        auto drawer_scope = ccui::sheet(ui, "Orbit", s.drawer, drawer);
        if (drawer_scope) sidebar(ui, s, true);
    }

    ccui::SheetOptions sheet{};
    sheet.size = s.panes == 1 ? vw : 420.0f;
    {
        auto sheet_scope = ccui::sheet(ui, issues[s.selected].key, s.sheet, sheet);
        if (sheet_scope) detail(ui, s, true);
    }

    const int c = ccui::command_palette(ui, s.palette, kCommands, kCommandCount);
    if (c >= 0) {
        ccui::ToastOptions toast{};
        toast.tone = CUI_TONE_SUCCESS;
        ccui::toast(ui, kCommands[c].title, &toast);
    }
}

}  // namespace

int main() {
    AppState state;
    state.nav = 6;

    cui_app_desc desc{};
    desc.title = "Orbit";
    desc.width = 1440;
    desc.height = 900;
    desc.theme = CUI_THEME_DARK;
    desc.accent = CUI_ACCENT_NEUTRAL;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
