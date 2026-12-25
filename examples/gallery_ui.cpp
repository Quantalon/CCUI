/* The component gallery: sidebar, the core component pages and the overlays.
 *
 * The CCUI port of CUI/examples/gallery_ui.c. The extended pages live in
 * gallery_more.cpp, exactly like gallery_more.c. */
#include "gallery.hpp"

#include <ccui/components.hpp>

#include <cstdio>
#include <cstring>

namespace gallery {
namespace {

const char* const kPageNames[kPageCount] = {
    "Overview", "Buttons", "Inputs", "Selection", "Navigation",
    "Overlays", "Feedback", "Data display", "Charts",
};
const char* const kPageIcons[kPageCount] = {
    CUI_ICON_LAYOUT_DASHBOARD, CUI_ICON_ZAP, CUI_ICON_TYPE, CUI_ICON_SLIDERS_HORIZONTAL,
    CUI_ICON_COMPASS, CUI_ICON_LAYERS, CUI_ICON_BELL, CUI_ICON_DATABASE, CUI_ICON_CHART_LINE,
};

struct SwatchData {
    cui_color color;
    bool selected;
};

void paint_swatch(cui_ctx* ui, cui_rect r, void* user) {
    auto* d = static_cast<SwatchData*>(user);
    cui_vec2 center{};
    center.x = r.x + r.w / 2;
    center.y = r.y + r.h / 2;
    if (d->selected) {
        cui_draw_circle(ui, center, r.w / 2, cui_color_of(ui, CUI_COLOR_FOREGROUND));
    }
    cui_draw_circle(ui, center, r.w / 2 - (d->selected ? 2.0f : 0.0f),
                    cui_color_of(ui, CUI_COLOR_SURFACE_MUTED));
    cui_draw_circle(ui, center, r.w / 2 - 4, d->color);
}

void sidebar(ccui::ContextRef ui, State& g, bool drawer) {
    cui_box sidebar_opts{};
    sidebar_opts.width = drawer ? CUI_FILL : CUI_PX(240);
    sidebar_opts.height = CUI_FILL;
    sidebar_opts.bg = drawer ? CUI_TRANSPARENT : CUI_COLOR_SURFACE_MUTED;
    sidebar_opts.pad = drawer ? 0.0f : 12.0f;
    sidebar_opts.gap = 2;
    {
        auto sidebar_scope = ccui::column(ui, sidebar_opts);

        if (!drawer) {
            cui_box brand{};
            brand.gap = 10;
            brand.pad_x = 8;
            brand.pad_top = 6;
            brand.pad_bottom = 18;
            {
                auto brand_scope = ccui::row(ui, brand);

                cui_box logo{};
                logo.width = CUI_PX(28);
                logo.height = CUI_PX(28);
                logo.radius = 9;
                logo.bg = CUI_COLOR_FOREGROUND;
                logo.dir = CUI_STACK;
                logo.align = CUI_ALIGN_CENTER;
                logo.justify = CUI_JUSTIFY_CENTER;
                {
                    auto logo_scope = ccui::box(ui, logo);
                    ccui::TextOptions mark{};
                    mark.font = CUI_FONT_DISPLAY;
                    mark.size = 16;
                    mark.color = CUI_COLOR_BACKGROUND;
                    mark.line_height = 1.0f;
                    ccui::text(ui, "C", &mark);
                }

                ccui::TextOptions title{};
                title.font = CUI_FONT_MEDIUM;
                title.size = 15;
                title.nowrap = true;
                ccui::text(ui, "CUI", &title);

                ccui::spacer(ui);

                char version[16];
                std::snprintf(version, sizeof version, "v%d.%d", CUI_VERSION_MAJOR,
                              CUI_VERSION_MINOR);
                ccui::BadgeOptions badge{};
                badge.size = CUI_SIZE_SM;
                ccui::badge(ui, version, &badge);
            }
        }

        cui_scroll_opts nav{};
        nav.id = "nav";
        nav.height = CUI_FILL;
        nav.gap = 2;
        {
            auto nav_scope = ccui::scroll(ui, nav);

            ccui::nav_section(ui, "Components");
            for (int i = 0; i < kPageCount; ++i) {
                ccui::NavOptions item{};
                item.icon = kPageIcons[i];
                item.selected = g.page == i;
                item.group = "pages";
                if (ccui::nav_item(ui, kPageNames[i], &item)) {
                    g.page = i;
                    g.drawer = false;
                    ccui::scroll_to(ui, "main", 0);
                }
            }

            ccui::gap(ui, 10);
            ccui::nav_section(ui, "Extended");
            for (int i = 0; i < more_count(); ++i) {
                ccui::NavOptions item{};
                item.icon = more_icon(i);
                item.selected = g.page == kPageCount + i;
                item.group = "pages";
                if (ccui::nav_item(ui, more_name(i), &item)) {
                    g.page = kPageCount + i;
                    g.drawer = false;
                    ccui::scroll_to(ui, "main", 0);
                }
            }
        }

        cui_box footer{};
        footer.gap = 12;
        footer.pad = 8;
        {
            auto footer_scope = ccui::column(ui, footer);

            const char* modes[2] = {"Light", "Dark"};
            const char* mode_icons[2] = {CUI_ICON_SUN, CUI_ICON_MOON};
            int mode = g.dark ? 1 : 0;
            ccui::SegmentedOptions theme{};
            theme.full_width = true;
            theme.icons = mode_icons;
            theme.size = CUI_SIZE_SM;
            if (ccui::segmented(ui, "theme", modes, 2, mode, &theme)) {
                g.dark = mode == 1;
                ccui::set_theme(ui, g.dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
            }

            cui_box swatches{};
            swatches.justify = CUI_JUSTIFY_BETWEEN;
            {
                auto swatch_scope = ccui::row(ui, swatches);
                static const unsigned hex[CUI_ACCENT_COUNT] = {0x555555, 0x7747ff, 0x0562ef,
                                                               0x00864b, 0xf3ad20, 0xc25300,
                                                               0xd1403a, 0xd23286};
                for (int a = 0; a < CUI_ACCENT_COUNT; ++a) {
                    SwatchData d{};
                    d.color = CUI_RGB(hex[a]);
                    d.selected = g.accent == a;
                    char id[32];
                    std::snprintf(id, sizeof id, "accent-%d", a);
                    const cui_canvas_result r =
                        ccui::canvas(ui, id, CUI_PX(22), CUI_PX(22), paint_swatch, &d, sizeof d);
                    ccui::tooltip(ui, ccui::accent_name(static_cast<cui_accent>(a)));
                    if (r.clicked) {
                        g.accent = a;
                        ccui::set_accent(ui, static_cast<cui_accent>(a));
                    }
                }
            }
        }
    }
}

/* ---- pages ---- */

void page_overview(ccui::ContextRef ui, State& g) {
    cui_box intro{};
    intro.gap = 14;
    intro.pad_bottom = 8;
    {
        auto intro_scope = ccui::column(ui, intro);
        ccui::heading(ui, "Components for C", 1);
        ccui::TextOptions blurb{};
        blurb.color = CUI_COLOR_TEXT_SECONDARY;
        blurb.size = 15;
        ccui::text(ui,
                   "Forms, tables, charts, planning boards and chat pieces that draw themselves the "
                   "same way on Windows, macOS and Linux. Most work from the keyboard.",
                   &blurb);

        cui_box actions{};
        actions.gap = 8;
        actions.pad_top = 6;
        actions.wrap = true;
        {
            auto actions_scope = ccui::row(ui, actions);
            ccui::ButtonOptions browse{};
            browse.variant = CUI_BUTTON_PRIMARY;
            browse.icon_right = CUI_ICON_ARROW_RIGHT;
            if (ccui::button(ui, "Browse components", &browse)) g.page = kButtons;

            ccui::ButtonOptions palette{};
            palette.variant = CUI_BUTTON_OUTLINE;
            palette.icon = CUI_ICON_COMMAND;
            if (ccui::button(ui, "Open command palette", &palette)) g.palette_open = true;
        }
    }

    cui_box metrics{};
    metrics.dir = CUI_GRID;
    metrics.columns = 3;
    metrics.min_column_width = 200;
    metrics.gap = 16;
    {
        auto metrics_scope = ccui::box(ui, metrics);
        static const float spark[] = {9, 7, 8, 6, 5, 6, 4, 4, 3};
        ccui::MetricOptions components{};
        components.icon = CUI_ICON_BOX;
        ccui::metric(ui, "Components", "210", &components);
        ccui::MetricOptions frame{};
        frame.delta = -18.0f;
        frame.delta_label = "-18% vs v0.9";
        frame.lower_is_better = true;
        frame.spark = spark;
        frame.spark_count = 9;
        frame.icon = CUI_ICON_ZAP;
        ccui::metric(ui, "Frame time", "0.4 ms", &frame);
        ccui::MetricOptions deps{};
        deps.icon = CUI_ICON_PACKAGE;
        ccui::metric(ui, "Dependencies", "0", &deps);
    }

    cui_box columns{};
    columns.dir = CUI_GRID;
    columns.columns = 2;
    columns.min_column_width = 260;
    columns.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns);

        cui_card_opts workspace{};
        workspace.gap = 16;
        {
            auto card_scope = ccui::card(ui, workspace);

            cui_box heading_box{};
            heading_box.gap = 4;
            {
                auto heading_scope = ccui::column(ui, heading_box);
                ccui::heading(ui, "Create a workspace", 4);
                ccui::secondary(ui, "You can invite people once it exists.");
            }

            ccui::InputOptions name{};
            name.label = "Name";
            name.placeholder = "Your name";
            ccui::input(ui, "ov-name", g.name, sizeof g.name, &name);

            ccui::InputOptions email{};
            email.label = "Email";
            email.icon = CUI_ICON_MAIL;
            email.placeholder = "you@company.com";
            ccui::input(ui, "ov-email", g.email, sizeof g.email, &email);

            ccui::checkbox(ui, "Email me a weekly summary", g.terms);

            ccui::ButtonOptions create{};
            create.variant = CUI_BUTTON_PRIMARY;
            create.full_width = true;
            if (ccui::button(ui, "Create workspace", &create)) {
                ccui::ToastOptions toast{};
                toast.description = "It is empty for now. Start with a project.";
                toast.tone = CUI_TONE_SUCCESS;
                ccui::toast(ui, "Workspace created", &toast);
            }
        }

        cui_card_opts team{};
        team.gap = 12;
        {
            auto card_scope = ccui::card(ui, team);

            cui_box team_head{};
            {
                auto head_scope = ccui::row(ui, team_head);
                cui_box team_text{};
                team_text.gap = 4;
                team_text.width = CUI_FILL;
                {
                    auto text_scope = ccui::column(ui, team_text);
                    ccui::heading(ui, "Team", 4);
                    ccui::secondary(ui, "Four people, one owner.");
                }
                ccui::ButtonOptions invite{};
                invite.icon = CUI_ICON_USER_PLUS;
                invite.size = CUI_SIZE_SM;
                ccui::button(ui, "Invite", &invite);
            }

            static const char* people[4][3] = {
                {"Jonas Berg", "jonas@northlight.io", "Owner"},
                {"Priya Nair", "priya@harbor.dev", "Admin"},
                {"Tomas Rivera", "tomas@kiln.app", "Editor"},
                {"Lena Fischer", "lena@fischer.dev", "Viewer"},
            };
            for (int i = 0; i < 4; ++i) {
                cui_box row{};
                row.gap = 12;
                row.pad_y = 4;
                {
                    auto row_scope = ccui::row(ui, row);

                    ccui::AvatarOptions avatar{};
                    avatar.size = 34;
                    avatar.status = i == 0 ? "online" : i == 1 ? "away" : nullptr;
                    ccui::avatar(ui, people[i][0], &avatar);

                    cui_box text_box{};
                    text_box.width = CUI_FILL;
                    text_box.gap = 1;
                    {
                        auto text_scope = ccui::column(ui, text_box);

                        ccui::TextOptions person{};
                        person.font = CUI_FONT_MEDIUM;
                        person.nowrap = true;
                        ccui::text(ui, people[i][0], &person);

                        ccui::TextOptions mail{};
                        mail.size = 12;
                        mail.color = CUI_COLOR_TEXT_SECONDARY;
                        mail.nowrap = true;
                        ccui::text(ui, people[i][1], &mail);
                    }

                    ccui::BadgeOptions role{};
                    role.tone = i == 0 ? CUI_TONE_ACCENT : CUI_TONE_NEUTRAL;
                    ccui::badge(ui, people[i][2], &role);
                }
            }
        }
    }
}

void page_buttons(ccui::ContextRef ui, State& g) {
    section(ui, "Variants", "One primary action per view. Secondary for everything else.");
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 8;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);
            ccui::ButtonOptions primary{};
            primary.variant = CUI_BUTTON_PRIMARY;
            ccui::button(ui, "Primary", &primary);
            ccui::button(ui, "Secondary");
            ccui::ButtonOptions outline{};
            outline.variant = CUI_BUTTON_OUTLINE;
            ccui::button(ui, "Outline", &outline);
            ccui::ButtonOptions ghost{};
            ghost.variant = CUI_BUTTON_GHOST;
            ccui::button(ui, "Ghost", &ghost);
            ccui::ButtonOptions danger{};
            danger.variant = CUI_BUTTON_DANGER;
            ccui::button(ui, "Danger", &danger);
            ccui::ButtonOptions link{};
            link.variant = CUI_BUTTON_LINK;
            ccui::button(ui, "Link", &link);
        }
    }

    section(ui, "Sizes and icons", nullptr);
    cui_card_opts sizes_card{};
    sizes_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, sizes_card);

        cui_box sizes{};
        sizes.gap = 8;
        sizes.wrap = true;
        {
            auto row_scope = ccui::row(ui, sizes);
            ccui::ButtonOptions small{};
            small.size = CUI_SIZE_SM;
            ccui::button(ui, "Small", &small);
            ccui::button(ui, "Medium");
            ccui::ButtonOptions large{};
            large.size = CUI_SIZE_LG;
            ccui::button(ui, "Large", &large);
        }

        cui_box icons{};
        icons.gap = 8;
        icons.wrap = true;
        {
            auto row_scope = ccui::row(ui, icons);
            ccui::ButtonOptions create{};
            create.variant = CUI_BUTTON_PRIMARY;
            create.icon = CUI_ICON_PLUS;
            ccui::button(ui, "New project", &create);

            ccui::ButtonOptions download{};
            download.icon = CUI_ICON_DOWNLOAD;
            ccui::button(ui, "Download", &download);

            ccui::ButtonOptions next{};
            next.variant = CUI_BUTTON_OUTLINE;
            next.icon_right = CUI_ICON_ARROW_RIGHT;
            ccui::button(ui, "Continue", &next);

            ccui::ButtonOptions copy{};
            copy.tooltip = "Copy";
            copy.shortcut = "Ctrl C";
            ccui::icon_button(ui, CUI_ICON_COPY, &copy);

            ccui::ButtonOptions share{};
            share.tooltip = "Share";
            ccui::icon_button(ui, CUI_ICON_SHARE_2, &share);

            ccui::ButtonOptions heart{};
            heart.tooltip = "Like";
            heart.variant = CUI_BUTTON_OUTLINE;
            ccui::icon_button(ui, CUI_ICON_HEART, &heart);

            ccui::ButtonOptions trash{};
            trash.tooltip = "Delete";
            trash.variant = CUI_BUTTON_SECONDARY;
            ccui::icon_button(ui, CUI_ICON_TRASH_2, &trash);
        }
    }

    section(ui, "States", "Loading keeps the label so the layout does not jump.");
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 8;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            ccui::ButtonOptions save{};
            save.variant = CUI_BUTTON_PRIMARY;
            save.loading = g.loading;
            if (ccui::button(ui, g.loading ? "Saving" : "Save changes", &save)) g.loading = true;

            if (ccui::button(ui, "Reset##loading")) g.loading = false;

            ccui::ButtonOptions disabled{};
            disabled.disabled = true;
            ccui::button(ui, "Disabled", &disabled);

            ccui::ButtonOptions selected{};
            selected.variant = CUI_BUTTON_GHOST;
            selected.selected = true;
            selected.icon = CUI_ICON_CHECK;
            ccui::button(ui, "Selected", &selected);
        }
    }

    section(ui, "Groups, copy and hold to confirm",
            "Hold the button until it fills to confirm a destructive action.");
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 12;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            {
                auto group = ccui::button_group(ui);
                ccui::ButtonOptions bold{};
                bold.icon = CUI_ICON_BOLD;
                ccui::button(ui, "Bold##group", &bold);
                ccui::ButtonOptions italic{};
                italic.icon = CUI_ICON_ITALIC;
                ccui::button(ui, "Italic##group", &italic);
                ccui::ButtonOptions underline{};
                underline.icon = CUI_ICON_UNDERLINE;
                ccui::button(ui, "Underline##group", &underline);
            }

            cui_box install{};
            install.gap = 6;
            install.bg = CUI_COLOR_SURFACE_MUTED;
            install.radius = 18;
            install.pad_left = 14;
            install.pad_right = 4;
            install.pad_y = 2;
            {
                auto install_scope = ccui::row(ui, install);
                ccui::TextOptions command{};
                command.font = CUI_FONT_MONO;
                command.nowrap = true;
                ccui::text(ui, "npm i cui", &command);
                ccui::copy_button(ui, "install", "npm i cui");
            }

            ccui::HoldOptions hold{};
            hold.icon = CUI_ICON_TRASH_2;
            if (ccui::hold_button(ui, "Hold to delete", &hold)) {
                ccui::ToastOptions toast{};
                toast.tone = CUI_TONE_DANGER;
                ccui::toast(ui, "Deleted", &toast);
            }
        }
    }

    section(ui, "Segmented control", "A highlight glides to the selected option.");
    cui_card_opts segmented_card{};
    segmented_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, segmented_card);
        const char* views[3] = {"List", "Board", "Timeline"};
        const char* view_icons[3] = {CUI_ICON_LIST, CUI_ICON_LAYOUT_DASHBOARD, CUI_ICON_HISTORY};
        ccui::SegmentedOptions view_opts{};
        view_opts.icons = view_icons;
        ccui::segmented(ui, "view", views, 3, g.seg_view, &view_opts);

        const char* ranges[4] = {"Day", "Week", "Month", "Year"};
        ccui::SegmentedOptions range_opts{};
        range_opts.size = CUI_SIZE_SM;
        ccui::segmented(ui, "range", ranges, 4, g.seg_size, &range_opts);
    }

    section(ui, "Dropdown menu", nullptr);
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 8;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            ccui::MenuOptions options{};
            options.icon = CUI_ICON_SETTINGS;
            {
                auto menu = ccui::menu(ui, "Options", options);
                if (menu) {
                    ccui::menu_label(ui, "Project");
                    ccui::MenuItemOptions rename{};
                    rename.icon = CUI_ICON_PENCIL;
                    rename.shortcut = "F2";
                    ccui::menu_item(ui, "Rename", &rename);
                    ccui::MenuItemOptions duplicate{};
                    duplicate.icon = CUI_ICON_COPY;
                    duplicate.shortcut = "Ctrl D";
                    ccui::menu_item(ui, "Duplicate", &duplicate);
                    ccui::MenuItemOptions share{};
                    share.icon = CUI_ICON_SHARE_2;
                    ccui::menu_item(ui, "Share", &share);
                    ccui::menu_separator(ui);
                    ccui::MenuItemOptions remove{};
                    remove.icon = CUI_ICON_TRASH_2;
                    remove.danger = true;
                    if (ccui::menu_item(ui, "Delete", &remove)) g.confirm_open = true;
                }
            }

            ccui::MenuOptions more{};
            more.icon_only = true;
            more.icon = CUI_ICON_ELLIPSIS;
            {
                auto menu = ccui::menu(ui, "More actions", more);
                if (menu) {
                    ccui::MenuItemOptions archive{};
                    archive.icon = CUI_ICON_ARCHIVE;
                    ccui::menu_item(ui, "Archive", &archive);
                    ccui::MenuItemOptions export_item{};
                    export_item.icon = CUI_ICON_DOWNLOAD;
                    ccui::menu_item(ui, "Export", &export_item);
                }
            }
        }
    }
}

void page_inputs(ccui::ContextRef ui, State& g) {
    section(ui, "Text fields", "Labels above, hints and errors below.");
    cui_card_opts fields_card{};
    fields_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, fields_card);

        cui_box fields{};
        fields.dir = CUI_GRID;
        fields.columns = 2;
        fields.min_column_width = 260;
        fields.gap = 16;
        {
            auto grid = ccui::box(ui, fields);

            ccui::InputOptions name{};
            name.label = "Full name";
            name.placeholder = "Maya Okafor";
            ccui::input(ui, "name", g.name, sizeof g.name, &name);

            ccui::InputOptions email{};
            email.label = "Email";
            email.icon = CUI_ICON_AT_SIGN;
            email.hint = "We never share your email.";
            ccui::input(ui, "email", g.email, sizeof g.email, &email);

            ccui::InputOptions password{};
            password.label = "Password";
            password.password = true;
            password.placeholder = "At least 8 characters";
            password.error = (g.password[0] && std::strlen(g.password) < 8)
                                 ? "Use 8 or more characters."
                                 : nullptr;
            ccui::input(ui, "password", g.password, sizeof g.password, &password);

            ccui::InputOptions search{};
            search.label = "Search";
            search.placeholder = "Search projects";
            ccui::search(ui, "search", g.search, sizeof g.search, &search);
        }

        ccui::InputOptions bio{};
        bio.label = "About";
        bio.height = 96;
        bio.hint = "Markdown is supported.";
        ccui::textarea(ui, "bio", g.bio, sizeof g.bio, &bio);
    }

    section(ui, "Tags, codes and password strength", nullptr);
    cui_card_opts details_card{};
    details_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, details_card);

        ccui::TagOptions tags{};
        tags.label = "Topics";
        tags.placeholder = "Add a topic";
        ccui::tag_input(ui, "tags", g.tags, sizeof g.tags, &tags);

        cui_box otp_box{};
        otp_box.gap = 8;
        {
            auto otp_scope = ccui::column(ui, otp_box);
            ccui::label(ui, "Verification code");
            if (ccui::otp_input(ui, "otp", g.otp, 6)) {
                ccui::ToastOptions toast{};
                toast.tone = CUI_TONE_SUCCESS;
                ccui::toast(ui, "Code entered", &toast);
            }
        }

        cui_box strength{};
        strength.gap = 8;
        {
            auto strength_scope = ccui::column(ui, strength);
            ccui::InputOptions password{};
            password.label = "New password";
            password.password = true;
            password.placeholder = "Try a long passphrase";
            ccui::input(ui, "new-pw", g.password, sizeof g.password, &password);
            ccui::password_strength(ui, g.password);
        }
    }

    section(ui, "Pickers", nullptr);
    cui_card_opts pickers_card{};
    pickers_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, pickers_card);

        cui_box grid_box{};
        grid_box.dir = CUI_GRID;
        grid_box.columns = 2;
        grid_box.min_column_width = 260;
        grid_box.gap = 16;
        {
            auto grid = ccui::box(ui, grid_box);

            static const char* countries[] = {"Canada",   "Denmark", "Germany", "Iran", "Japan",
                                              "Kenya",    "Netherlands", "Portugal", "United States"};
            ccui::SelectOptions country{};
            country.label = "Country";
            ccui::select(ui, "country", countries, 9, g.country, &country);

            static const char* frameworks[] = {"C99", "C11",  "C17",  "C23",         "C++17",
                                               "Objective-C", "Zig", "Odin", "Rust"};
            ccui::SelectOptions language{};
            language.label = "Language";
            language.searchable = true;
            language.placeholder = "Pick a language";
            ccui::select(ui, "framework", frameworks, 9, g.framework, &language);

            ccui::DateOptions due{};
            due.label = "Due date";
            ccui::date_picker(ui, "due", g.date, &due);

            ccui::NumberOptions seats{};
            seats.label = "Seats";
            seats.width = CUI_FILL;
            ccui::number(ui, "qty", g.quantity, 0, 99, &seats);
        }

        cui_box brand{};
        brand.gap = 6;
        {
            auto brand_scope = ccui::column(ui, brand);
            ccui::label(ui, "Brand color");
            ccui::color_picker(ui, "brand", g.color);
        }
    }
}

void page_selection(ccui::ContextRef ui, State& g) {
    cui_box columns{};
    columns.dir = CUI_GRID;
    columns.columns = 2;
    columns.min_column_width = 260;
    columns.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns);

        cui_box checks{};
        checks.gap = 12;
        {
            auto checks_scope = ccui::column(ui, checks);
            section(ui, "Checkbox", nullptr);
            cui_card_opts card{};
            card.gap = 14;
            {
                auto card_scope = ccui::card(ui, card);
                ccui::CheckOptions news{};
                news.description = "Product news, at most once a month.";
                ccui::checkbox(ui, "Email notifications", g.newsletter, &news);

                ccui::CheckOptions marketing{};
                marketing.description = "Offers from our partners.";
                ccui::checkbox(ui, "Marketing", g.marketing, &marketing);

                ccui::CheckOptions disabled{};
                disabled.disabled = true;
                ccui::checkbox(ui, "Disabled option", g.terms, &disabled);
            }
        }

        cui_box switches{};
        switches.gap = 12;
        {
            auto switches_scope = ccui::column(ui, switches);
            section(ui, "Switch", nullptr);
            cui_card_opts card{};
            card.gap = 14;
            {
                auto card_scope = ccui::card(ui, card);
                ccui::toggle(ui, "Wi-Fi", g.wifi);
                ccui::toggle(ui, "Bluetooth", g.bluetooth);
                g.bluetooth_rect = ccui::last_rect(ui);
                ccui::CheckOptions airplane{};
                airplane.description = "Turns off all radios.";
                ccui::toggle(ui, "Airplane mode", g.airplane, &airplane);
            }
        }
    }

    section(ui, "Radio group", nullptr);
    cui_card_opts radios_card{};
    radios_card.gap = 12;
    {
        auto card_scope = ccui::card(ui, radios_card);
        ccui::CheckOptions every{};
        every.description = "Save as you type. Uses the most disk.";
        ccui::radio(ui, "Every change", g.plan, 0, &every);

        ccui::CheckOptions five{};
        five.description = "A good balance for most projects.";
        ccui::radio(ui, "Every 5 minutes", g.plan, 1, &five);

        ccui::CheckOptions save{};
        save.description = "Nothing is written until you press Ctrl S.";
        ccui::radio(ui, "Only when I save", g.plan, 2, &save);
    }

    section(ui, "Radio cards", "For choices that need a sentence of explanation.");
    {
        static const cui_choice places[] = {
            {"This computer", "Saved next to the project. Nothing leaves the machine.",
             CUI_ICON_MONITOR, nullptr},
            {"Team server", "Synced to your company server every few minutes.", CUI_ICON_SERVER,
             "Default"},
            {"Both", "A local copy, uploaded to the server every night.", CUI_ICON_LAYERS, nullptr},
        };
        ccui::radio_cards(ui, "places", places, 3, g.plan_card);
    }

    section(ui, "Sliders", "Drag past either end: the track stretches like rubber.");
    cui_card_opts sliders_card{};
    sliders_card.gap = 20;
    {
        auto card_scope = ccui::card(ui, sliders_card);

        ccui::SliderOptions volume{};
        volume.show_value = true;
        ccui::slider(ui, "Volume", g.volume, 0, 100, &volume);

        ccui::SliderOptions brightness{};
        brightness.step = 10;
        brightness.show_value = true;
        brightness.format = "%.0f%%";
        ccui::slider(ui, "Brightness", g.brightness, 0, 100, &brightness);

        ccui::range_slider(ui, "Price range", g.lo, g.hi, 0, 100);
    }

    section(ui, "Chips and rating", nullptr);
    cui_card_opts chips_card{};
    chips_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, chips_card);
        cui_box chips_box{};
        chips_box.gap = 8;
        chips_box.wrap = true;
        {
            auto chips_scope = ccui::row(ui, chips_box);
            static const char* chips[6] = {"Design",  "Engineering", "Marketing",
                                           "Sales",   "Support",     "Finance"};
            for (int i = 0; i < 6; ++i) ccui::chip(ui, chips[i], g.chips[i]);
        }
        ccui::rating(ui, "rating", g.rating, 5);
    }
}

void page_navigation(ccui::ContextRef ui, State& g) {
    section(ui, "Tabs", "The indicator slides to the active tab.");
    cui_card_opts tabs_card{};
    tabs_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, tabs_card);

        const char* tabs[4] = {"Overview", "Analytics", "Reports", "Settings"};
        ccui::tabs(ui, "tabs", tabs, 4, g.tab);

        cui_box content{};
        content.gap = 6;
        content.pad_y = 4;
        {
            auto content_scope = ccui::column(ui, content);
            ccui::label(ui, tabs[g.tab]);
            ccui::secondary(
                ui, "Tabs switch between views of the same thing. Content changes in place.");
        }

        const char* tabs2[3] = {"Account", "Password", "Billing"};
        const char* tab_icons[3] = {CUI_ICON_USER, CUI_ICON_LOCK, CUI_ICON_CREDIT_CARD};
        ccui::TabsOptions pill{};
        pill.variant = CUI_TABS_PILL;
        pill.icons = tab_icons;
        ccui::tabs(ui, "tabs2", tabs2, 3, g.tab2, &pill);
    }

    section(ui, "Breadcrumb and pagination", nullptr);
    cui_card_opts crumbs_card{};
    crumbs_card.gap = 18;
    {
        auto card_scope = ccui::card(ui, crumbs_card);

        const char* crumbs[4] = {"Home", "Projects", "CUI", "Settings"};
        const int clicked = ccui::breadcrumb(ui, crumbs, 4);
        if (clicked >= 0) ccui::toast(ui, crumbs[clicked]);

        ccui::pagination(ui, "pages", g.page_index, 12);
    }

    section(ui, "Stepper", nullptr);
    cui_card_opts step_card{};
    step_card.gap = 18;
    {
        auto card_scope = ccui::card(ui, step_card);

        const char* steps[4] = {"Account", "Workspace", "Invite team", "Done"};
        ccui::stepper(ui, steps, 4, g.step);

        cui_box buttons{};
        buttons.gap = 8;
        buttons.wrap = true;
        {
            auto buttons_scope = ccui::row(ui, buttons);

            ccui::ButtonOptions back{};
            back.disabled = g.step == 0;
            if (ccui::button(ui, "Back", &back)) --g.step;

            ccui::ButtonOptions next{};
            next.variant = CUI_BUTTON_PRIMARY;
            next.icon_right = CUI_ICON_ARROW_RIGHT;
            /* one id for both captions, so keyboard focus stays when Next becomes Finish */
            if (ccui::button(ui, g.step >= 3 ? "Finish###step_next" : "Next###step_next", &next)) {
                if (g.step < 3) {
                    ++g.step;
                } else {
                    ccui::ToastOptions toast{};
                    toast.tone = CUI_TONE_SUCCESS;
                    ccui::toast(ui, "All set", &toast);
                }
            }
        }
    }
}

void page_feedback(ccui::ContextRef ui) {
    section(ui, "Alerts", "Color only when something succeeded, needs attention or failed.");
    cui_box alerts{};
    alerts.gap = 10;
    {
        auto alerts_scope = ccui::column(ui, alerts);

        ccui::AlertOptions plain{};
        plain.description = "Restart to update to 1.1.";
        ccui::alert(ui, "A new version is available", &plain);

        ccui::AlertOptions success{};
        success.description = "Your invoice was paid on November 5.";
        success.tone = CUI_TONE_SUCCESS;
        ccui::alert(ui, "Payment received", &success);

        ccui::AlertOptions warning{};
        warning.description = "You have used 92% of your plan.";
        warning.tone = CUI_TONE_WARNING;
        warning.dismissible = true;
        ccui::alert(ui, "Storage almost full", &warning);

        ccui::AlertOptions danger{};
        danger.description = "Missing symbol cui_frame in main.c line 42.";
        danger.tone = CUI_TONE_DANGER;
        ccui::alert(ui, "Build failed", &danger);
    }

    cui_box columns{};
    columns.dir = CUI_GRID;
    columns.columns = 2;
    columns.min_column_width = 260;
    columns.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns);

        cui_card_opts progress_card{};
        progress_card.gap = 18;
        {
            auto card_scope = ccui::card(ui, progress_card);
            ccui::heading(ui, "Progress", 4);

            ccui::ProgressOptions upload{};
            upload.label = "Uploading assets";
            upload.show_value = true;
            ccui::progress(ui, 0.68f, &upload);

            ccui::ProgressOptions indexing{};
            indexing.label = "Indexing";
            indexing.indeterminate = true;
            ccui::progress(ui, 0.0f, &indexing);

            ccui::ProgressOptions exporting{};
            exporting.label = "Exporting clip.mp4";
            exporting.show_value = true;
            exporting.dither = true;
            ccui::progress(ui, 0.42f, &exporting);

            ccui::ProgressOptions syncing{};
            syncing.label = "Syncing library";
            syncing.indeterminate = true;
            syncing.dither = true;
            ccui::progress(ui, 0.0f, &syncing);

            ccui::meter(ui, "Storage", 18.4f, 20, "GB");

            cui_box spinners{};
            spinners.gap = 16;
            spinners.wrap = true;
            {
                auto spinner_scope = ccui::row(ui, spinners);
                ccui::spinner(ui, 16);
                ccui::spinner(ui, 22);
                ccui::spinner(ui, 28);
            }
        }

        cui_card_opts loading_card{};
        loading_card.gap = 14;
        {
            auto card_scope = ccui::card(ui, loading_card);
            ccui::heading(ui, "Loading", 4);

            cui_box loaders{};
            loaders.gap = 12;
            loaders.wrap = true;
            {
                auto loaders_scope = ccui::row(ui, loaders);
                ccui::skeleton(ui, CUI_PX(40), 40);

                cui_box lines{};
                lines.gap = 8;
                lines.width = CUI_FILL;
                {
                    auto lines_scope = ccui::column(ui, lines);
                    ccui::skeleton(ui, CUI_PCT(70), 12);
                    ccui::skeleton(ui, CUI_PCT(45), 12);
                }
            }

            ccui::skeleton(ui, CUI_FILL, 88);
            ccui::skeleton(ui, CUI_PCT(90), 12);
            ccui::skeleton(ui, CUI_PCT(60), 12);

            ccui::SkeletonGroupOptions group{};
            group.dither = true;
            group.gap = 10;
            {
                auto group_scope = ccui::skeleton_group(ui, group);

                cui_box head{};
                head.dir = CUI_ROW;
                head.gap = 12;
                head.align = CUI_ALIGN_CENTER;
                head.width = CUI_FILL;
                {
                    auto head_scope = ccui::row(ui, head);
                    ccui::skeleton(ui, CUI_PX(32), 32);

                    cui_box head_lines{};
                    head_lines.gap = 8;
                    head_lines.width = CUI_FILL;
                    {
                        auto head_lines_scope = ccui::column(ui, head_lines);
                        ccui::skeleton(ui, CUI_PCT(60), 8);
                        ccui::skeleton(ui, CUI_PCT(40), 8);
                    }
                }

                ccui::skeleton(ui, CUI_FILL, 8);
            }
        }

        cui_card_opts dither_card{};
        dither_card.gap = 14;
        {
            auto card_scope = ccui::card(ui, dither_card);
            ccui::heading(ui, "Dither spinners", 4);

            cui_box styles_row{};
            styles_row.gap = 20;
            styles_row.wrap = true;
            styles_row.align = CUI_ALIGN_CENTER;
            {
                auto styles_scope = ccui::row(ui, styles_row);
                static const cui_spinner_style styles[] = {
                    CUI_SPINNER_COMET,     CUI_SPINNER_DOT_MATRIX, CUI_SPINNER_FILL_DRAIN,
                    CUI_SPINNER_RADAR,     CUI_SPINNER_RIPPLE,     CUI_SPINNER_TRANSFER,
                    CUI_SPINNER_ORBIT,     CUI_SPINNER_BOUNCE,     CUI_SPINNER_SCAN,
                    CUI_SPINNER_PULSE,     CUI_SPINNER_SPIRAL,     CUI_SPINNER_PLASMA};
                for (const cui_spinner_style style : styles) {
                    ccui::SpinnerOptions dither_spinner{};
                    dither_spinner.style = style;
                    ccui::spinner(ui, 40, &dither_spinner);
                }
            }

            cui_box inline_row{};
            inline_row.gap = 10;
            inline_row.wrap = true;
            inline_row.align = CUI_ALIGN_CENTER;
            {
                auto inline_scope = ccui::row(ui, inline_row);

                cui_box filled{};
                filled.dir = CUI_ROW;
                filled.gap = 8;
                filled.align = CUI_ALIGN_CENTER;
                filled.pad_x = 14;
                filled.pad_y = 8;
                filled.radius = 10;
                filled.bg = CUI_COLOR_FOREGROUND;
                {
                    auto filled_scope = ccui::row(ui, filled);
                    ccui::SpinnerOptions saving{};
                    saving.style = CUI_SPINNER_COMET;
                    saving.color = CUI_COLOR_BACKGROUND;
                    ccui::spinner(ui, 14, &saving);

                    ccui::TextOptions saving_text{};
                    saving_text.font = CUI_FONT_MEDIUM;
                    saving_text.color = CUI_COLOR_BACKGROUND;
                    ccui::text(ui, "Saving\xe2\x80\xa6", &saving_text);
                }

                cui_box pill{};
                pill.dir = CUI_ROW;
                pill.gap = 8;
                pill.align = CUI_ALIGN_CENTER;
                pill.pad_x = 11;
                pill.pad_y = 6;
                pill.radius = 999;
                pill.border = 1;
                pill.bg = CUI_COLOR_SURFACE;
                {
                    auto pill_scope = ccui::row(ui, pill);
                    ccui::SpinnerOptions orbit{};
                    orbit.style = CUI_SPINNER_ORBIT;
                    ccui::spinner(ui, 14, &orbit);

                    ccui::TextOptions pill_text{};
                    pill_text.color = CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, "Syncing 24 files", &pill_text);
                }

                cui_box ripple_pill = pill;
                {
                    auto pill_scope = ccui::row(ui, ripple_pill);
                    ccui::SpinnerOptions ripple{};
                    ripple.style = CUI_SPINNER_RIPPLE;
                    ccui::spinner(ui, 14, &ripple);

                    ccui::TextOptions pill_text{};
                    pill_text.color = CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, "Connecting", &pill_text);
                }
            }

            /* a job that takes two seconds and then succeeds or fails, in turn */
            static double started = -1;
            static int runs = 0;
            const double since = ccui::time(ui) - started;
            const cui_status status = started < 0 ? CUI_STATUS_IDLE
                                    : since < 2   ? CUI_STATUS_BUSY
                                    : runs % 2    ? CUI_STATUS_SUCCESS
                                                  : CUI_STATUS_ERROR;
            cui_box job{};
            job.gap = 10;
            job.align = CUI_ALIGN_CENTER;
            {
                auto job_scope = ccui::row(ui, job);

                ccui::ButtonOptions upload{};
                upload.size = CUI_SIZE_SM;
                upload.disabled = status == CUI_STATUS_BUSY;
                if (ccui::button(ui, "Upload", &upload)) {
                    started = ccui::time(ui);
                    runs++;
                }

                ccui::StatusSpinnerOptions spin{};
                spin.size = 18;
                ccui::status_spinner(ui, "upload", status, &spin);

                ccui::TextOptions job_text{};
                job_text.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui,
                           status == CUI_STATUS_BUSY      ? "Uploading"
                           : status == CUI_STATUS_SUCCESS ? "Uploaded"
                           : status == CUI_STATUS_ERROR   ? "Upload failed"
                                                          : "",
                           &job_text);
            }
        }
    }

    cui_box columns2{};
    columns2.dir = CUI_GRID;
    columns2.columns = 2;
    columns2.min_column_width = 260;
    columns2.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns2);

        cui_card_opts activity_card{};
        activity_card.gap = 14;
        {
            auto card_scope = ccui::card(ui, activity_card);
            ccui::heading(ui, "Activity", 4);

            ccui::TimelineOptions deployed{};
            deployed.time = "2m ago";
            deployed.description = "Release 1.0.3 is live in all regions.";
            deployed.icon = CUI_ICON_ROCKET;
            deployed.tone = CUI_TONE_SUCCESS;
            ccui::timeline_item(ui, "Deployed to production", &deployed);

            ccui::TimelineOptions review{};
            review.time = "1h ago";
            review.description = "Jonas asked you to review the theming changes.";
            review.icon = CUI_ICON_MESSAGE_SQUARE;
            review.tone = CUI_TONE_INFO;
            ccui::timeline_item(ui, "Review requested", &review);

            ccui::TimelineOptions failed{};
            failed.time = "3h ago";
            failed.icon = CUI_ICON_CIRCLE_ALERT;
            failed.tone = CUI_TONE_DANGER;
            failed.last = true;
            ccui::timeline_item(ui, "Build failed", &failed);
        }

        cui_card_opts rings_card{};
        rings_card.gap = 14;
        {
            auto card_scope = ccui::card(ui, rings_card);
            ccui::heading(ui, "Goals", 4);

            cui_box rings{};
            rings.gap = 24;
            rings.justify = CUI_JUSTIFY_AROUND;
            {
                auto rings_scope = ccui::row(ui, rings);
                ccui::progress_ring(ui, "Onboarding", 0.72f, 104);
                ccui::progress_ring(ui, "Quota", 0.35f, 104);
            }
        }
    }

    section(ui, "Badges and avatars", nullptr);
    cui_card_opts people_card{};
    people_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, people_card);

        cui_box badges{};
        badges.gap = 8;
        badges.wrap = true;
        {
            auto badges_scope = ccui::row(ui, badges);
            ccui::badge(ui, "Draft");

            ccui::BadgeOptions accent{};
            accent.tone = CUI_TONE_ACCENT;
            ccui::badge(ui, "Recommended", &accent);

            ccui::BadgeOptions active{};
            active.tone = CUI_TONE_SUCCESS;
            active.dot = true;
            ccui::badge(ui, "Active", &active);

            ccui::BadgeOptions pending{};
            pending.tone = CUI_TONE_WARNING;
            pending.dot = true;
            ccui::badge(ui, "Pending", &pending);

            ccui::BadgeOptions overdue{};
            overdue.tone = CUI_TONE_DANGER;
            overdue.dot = true;
            ccui::badge(ui, "Overdue", &overdue);

            ccui::BadgeOptions beta{};
            beta.tone = CUI_TONE_VIOLET;
            ccui::badge(ui, "Beta", &beta);

            ccui::BadgeOptions fresh{};
            fresh.tone = CUI_TONE_INFO;
            fresh.solid = true;
            ccui::badge(ui, "New", &fresh);
        }

        cui_box avatars{};
        avatars.gap = 16;
        avatars.wrap = true;
        {
            auto avatars_scope = ccui::row(ui, avatars);
            ccui::AvatarOptions online{};
            online.size = 40;
            online.status = "online";
            ccui::avatar(ui, "Sam Whitfield", &online);

            ccui::AvatarOptions busy{};
            busy.size = 40;
            busy.status = "busy";
            ccui::avatar(ui, "Daniel Mensah", &busy);

            ccui::AvatarOptions square{};
            square.size = 40;
            square.square = true;
            ccui::avatar(ui, "Rosa Delgado", &square);

            static const char* team[] = {"Kwame Asante", "Hana Novak", "Elif Kaya", "Ben Carter",
                                          "Omar Haddad",  "Felix Moreau", "Iris Coleman"};
            ccui::avatar_group(ui, team, 7, 4, 32);
        }
    }

    cui_card_opts empty_card{};
    empty_card.pad = 0;
    {
        auto card_scope = ccui::card(ui, empty_card);
        ccui::EmptyOptions empty{};
        empty.icon = CUI_ICON_FOLDER_OPEN;
        empty.description = "A project holds your screens, their builds and who can see them.";
        empty.action = "New project";
        if (ccui::empty_state(ui, "No projects yet", &empty)) {
            ccui::ToastOptions toast{};
            toast.tone = CUI_TONE_SUCCESS;
            ccui::toast(ui, "Project created", &toast);
        }
    }
}

void page_overlays(ccui::ContextRef ui, State& g) {
    section(ui, "Dialogs and sheets", "Esc or a click outside closes them. Focus stays inside.");
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 8;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            ccui::ButtonOptions edit{};
            edit.icon = CUI_ICON_PENCIL;
            if (ccui::button(ui, "Edit profile", &edit)) g.dialog_open = true;

            ccui::ButtonOptions sheet{};
            sheet.icon = CUI_ICON_PANEL_LEFT;
            if (ccui::button(ui, "Open sheet", &sheet)) g.sheet_open = true;

            ccui::ButtonOptions remove{};
            remove.variant = CUI_BUTTON_DANGER;
            remove.icon = CUI_ICON_TRASH_2;
            if (ccui::button(ui, "Delete project", &remove)) g.confirm_open = true;

            ccui::ButtonOptions palette{};
            palette.variant = CUI_BUTTON_OUTLINE;
            palette.icon = CUI_ICON_COMMAND;
            palette.tooltip = "Search everything";
            palette.shortcut = "Ctrl K";
            if (ccui::button(ui, "Command palette", &palette)) g.palette_open = true;
        }
    }

    section(ui, "Popover and context menu", nullptr);
    cui_card_opts popover_card{};
    popover_card.gap = 16;
    {
        auto card_scope = ccui::card(ui, popover_card);

        cui_box row{};
        row.gap = 8;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            ccui::ButtonOptions filters_button{};
            filters_button.icon = CUI_ICON_FILTER;
            if (ccui::button(ui, "Filters", &filters_button)) ccui::popover_toggle(ui, "filters");

            ccui::PopoverOptions filters{};
            filters.width = 280;
            if (auto popover = ccui::popover(ui, "filters", filters)) {
                ccui::label(ui, "Filter results");
                ccui::checkbox(ui, "Only active", g.newsletter);
                ccui::checkbox(ui, "Include archived", g.marketing);

                ccui::SliderOptions score{};
                score.show_value = true;
                ccui::slider(ui, "Minimum score", g.brightness, 0, 100, &score);

                cui_box footer{};
                footer.gap = 8;
                footer.justify = CUI_JUSTIFY_END;
                {
                    auto footer_scope = ccui::row(ui, footer);
                    ccui::ButtonOptions apply{};
                    apply.variant = CUI_BUTTON_PRIMARY;
                    apply.size = CUI_SIZE_SM;
                    if (ccui::button(ui, "Apply", &apply)) ccui::popover_close(ui, "filters");
                }
            }
        }

        cui_card_opts area{};
        area.muted = true;
        area.id = "ctx-area";
        area.pad = 28;
        area.align = CUI_ALIGN_CENTER;
        area.hoverable = true;
        {
            auto area_scope = ccui::card(ui, area);
            ccui::icon(ui, CUI_ICON_ELLIPSIS, 18, CUI_COLOR_TEXT_MUTED);

            ccui::TextOptions hint{};
            hint.color = CUI_COLOR_TEXT_SECONDARY;
            hint.align = CUI_TEXT_CENTER;
            ccui::text(ui, "Right click this area", &hint);
        }

        if (auto context = ccui::context_menu(ui, "ctx")) {
            ccui::MenuItemOptions cut{};
            cut.icon = CUI_ICON_SCISSORS;
            cut.shortcut = "Ctrl X";
            ccui::menu_item(ui, "Cut", &cut);

            ccui::MenuItemOptions copy{};
            copy.icon = CUI_ICON_COPY;
            copy.shortcut = "Ctrl C";
            ccui::menu_item(ui, "Copy", &copy);

            ccui::MenuItemOptions paste{};
            paste.icon = CUI_ICON_CLIPBOARD;
            paste.shortcut = "Ctrl V";
            ccui::menu_item(ui, "Paste", &paste);

            ccui::menu_separator(ui);

            ccui::MenuItemOptions remove{};
            remove.icon = CUI_ICON_TRASH_2;
            remove.danger = true;
            ccui::menu_item(ui, "Delete", &remove);
        }
    }

    section(ui, "Toasts", "They stack, expand on hover and pause while you read.");
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 8;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            if (ccui::button(ui, "Save profile")) {
                ccui::ToastOptions toast{};
                toast.description = "Your profile is up to date.";
                toast.tone = CUI_TONE_SUCCESS;
                ccui::toast(ui, "Changes saved", &toast);
            }
            if (ccui::button(ui, "Upload a 30 MB file")) {
                ccui::ToastOptions toast{};
                toast.description = "The file is larger than 25 MB.";
                toast.tone = CUI_TONE_DANGER;
                ccui::toast(ui, "Upload failed", &toast);
            }
            if (ccui::button(ui, "Archive a message")) {
                ccui::ToastOptions toast{};
                toast.action = "Undo";
                ccui::toast(ui, "Message archived", &toast);
            }
            if (ccui::button(ui, "Check for updates")) {
                ccui::ToastOptions toast{};
                toast.description = "Version 1.1 is ready to install.";
                toast.tone = CUI_TONE_INFO;
                ccui::toast(ui, "Update available", &toast);
            }
        }
    }

    section(ui, "Tooltips", nullptr);
    {
        auto card_scope = ccui::card(ui);
        cui_box row{};
        row.gap = 4;
        row.wrap = true;
        {
            auto row_scope = ccui::row(ui, row);

            ccui::ButtonOptions bold{};
            bold.tooltip = "Bold";
            bold.shortcut = "Ctrl B";
            ccui::icon_button(ui, CUI_ICON_BOLD, &bold);

            ccui::ButtonOptions italic{};
            italic.tooltip = "Italic";
            italic.shortcut = "Ctrl I";
            ccui::icon_button(ui, CUI_ICON_ITALIC, &italic);

            ccui::ButtonOptions underline{};
            underline.tooltip = "Underline";
            underline.shortcut = "Ctrl U";
            ccui::icon_button(ui, CUI_ICON_UNDERLINE, &underline);

            ccui::separator(ui);

            ccui::ButtonOptions align_left{};
            align_left.tooltip = "Align left";
            ccui::icon_button(ui, CUI_ICON_ALIGN_LEFT, &align_left);

            ccui::ButtonOptions bullets{};
            bullets.tooltip = "Bulleted list";
            ccui::icon_button(ui, CUI_ICON_LIST, &bullets);

            ccui::ButtonOptions link{};
            link.tooltip = "Insert link";
            ccui::icon_button(ui, CUI_ICON_LINK, &link);
        }
    }
}

struct PersonRow {
    const char* name;
    const char* email;
    const char* role;
    const char* status;
    int status_tone;
    const char* amount;
};

void page_data(ccui::ContextRef ui, State& g) {
    section(ui, "Table", "Sortable columns, row selection and components in cells.");
    static PersonRow rows[] = {
        {"Jonas Berg", "jonas@northlight.io", "Owner", "Active", CUI_TONE_SUCCESS, "$12,384"},
        {"Priya Nair", "priya@harbor.dev", "Admin", "Active", CUI_TONE_SUCCESS, "$9,846"},
        {"Tomas Rivera", "tomas@kiln.app", "Editor", "Invited", CUI_TONE_WARNING, "$7,215"},
        {"Lena Fischer", "lena@fischer.dev", "Viewer", "Active", CUI_TONE_SUCCESS, "$3,127"},
        {"Aiko Tanaka", "aiko@tanaka.design", "Editor", "Suspended", CUI_TONE_DANGER, "$1,962"},
    };
    int order[5] = {0, 1, 2, 3, 4};
    for (int i = 1; i < 5; ++i) {
        int v = order[i];
        int j = i - 1;
        while (j >= 0) {
            const char* a = g.sort.column == 0   ? rows[order[j]].name
                            : g.sort.column == 2 ? rows[order[j]].role
                                                 : rows[order[j]].status;
            const char* b = g.sort.column == 0   ? rows[v].name
                            : g.sort.column == 2 ? rows[v].role
                                                 : rows[v].status;
            const int c = std::strcmp(a, b);
            if (g.sort.descending ? c < 0 : c > 0) {
                order[j + 1] = order[j];
                --j;
            } else {
                break;
            }
        }
        order[j + 1] = v;
    }
    cui_table_column cols[5] = {
        {"Name", CUI_FILL, CUI_TEXT_LEFT, true},
        {"Email", CUI_GROW(1.2), CUI_TEXT_LEFT, false},
        {"Role", CUI_PX(110), CUI_TEXT_LEFT, true},
        {"Status", CUI_PX(120), CUI_TEXT_LEFT, true},
        {"Revenue", CUI_PX(110), CUI_TEXT_RIGHT, false},
    };
    ccui::TableOptions table_opts{};
    table_opts.sort = &g.sort;
    table_opts.selectable = true;
    if (auto table = ccui::table(ui, "people", cols, 5, &table_opts)) {
        for (int k = 0; k < 5; ++k) {
            PersonRow* r = &rows[order[k]];
            if (ccui::table_row(ui, g.selected_row == order[k])) g.selected_row = order[k];

            ccui::table_cell(ui);
            ccui::AvatarOptions avatar{};
            avatar.size = 26;
            ccui::avatar(ui, r->name, &avatar);
            ccui::TextOptions name{};
            name.font = CUI_FONT_MEDIUM;
            name.nowrap = true;
            ccui::text(ui, r->name, &name);

            ccui::table_cell(ui);
            ccui::TextOptions email{};
            email.color = CUI_COLOR_TEXT_SECONDARY;
            email.nowrap = true;
            ccui::text(ui, r->email, &email);

            ccui::table_cell_text(ui, r->role);

            ccui::table_cell(ui);
            ccui::BadgeOptions status{};
            status.tone = static_cast<cui_tone>(r->status_tone);
            status.dot = true;
            ccui::badge(ui, r->status, &status);

            ccui::table_cell_text(ui, r->amount);
        }
    }

    cui_box columns{};
    columns.dir = CUI_GRID;
    columns.columns = 2;
    columns.min_column_width = 260;
    columns.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns);

        cui_box tree_column{};
        tree_column.gap = 12;
        {
            auto tree_column_scope = ccui::column(ui, tree_column);
            section(ui, "Tree view", nullptr);

            cui_card_opts tree_card{};
            tree_card.pad = 10;
            tree_card.gap = 1;
            {
                auto card_scope = ccui::card(ui, tree_card);

                if (auto src = ccui::tree(ui, "src", g.tree_src)) {
                    if (auto components = ccui::tree(ui, "components", g.tree_ui)) {
                        static const char* files[] = {"button.c", "dialog.c", "slider.c",
                                                      "table.c"};
                        for (int i = 0; i < 4; ++i) {
                            cui_tree_opts leaf{};
                            leaf.leaf = true;
                            leaf.selected = g.selected_file == i;
                            auto node = ccui::tree(ui, files[i], leaf);
                            if (ccui::tree_clicked(ui)) g.selected_file = i;
                        }
                    }

                    if (auto assets = ccui::tree(ui, "assets", g.tree_assets)) {
                        cui_tree_opts image{};
                        image.leaf = true;
                        image.icon = CUI_ICON_IMAGE;
                        auto node = ccui::tree(ui, "logo.png", image);
                    }

                    cui_tree_opts main{};
                    main.leaf = true;
                    auto node = ccui::tree(ui, "main.c", main);
                }
            }
        }

        cui_box list_column{};
        list_column.gap = 12;
        {
            auto list_column_scope = ccui::column(ui, list_column);
            section(ui, "List", nullptr);

            cui_card_opts list_card{};
            list_card.pad = 8;
            list_card.gap = 2;
            {
                auto card_scope = ccui::card(ui, list_card);

                ccui::ListItemOptions review{};
                review.avatar = "Jonas Berg";
                review.subtitle = "Tomorrow at 10:00";
                review.trailing = "45m";
                ccui::list_item(ui, "Design review", &review);

                ccui::ListItemOptions release{};
                release.avatar = "Priya Nair";
                release.subtitle = "Ship it";
                release.trailing = "2h";
                release.selected = true;
                ccui::list_item(ui, "Release 1.0", &release);

                ccui::ListItemOptions planning{};
                planning.avatar = "Tomas Rivera";
                planning.subtitle = "Q1 roadmap";
                planning.trailing = "1h";
                ccui::list_item(ui, "Planning", &planning);
            }
        }
    }

    section(ui, "Reorderable list", "Drag a row. The others make room as you go.");
    cui_box reorder_box{};
    reorder_box.width = CUI_FILL;
    {
        /* the rows carry their own edges: no card around them */
        auto reorder_scope = ccui::column(ui, reorder_box);

        static const char* tasks[5] = {"Write the release notes", "Record the demo video",
                                       "Update the screenshots", "Tag version 1.0",
                                       "Post the announcement"};
        /* one tone per label, wherever it appears */
        static const int tones[5] = {CUI_TONE_INFO, CUI_TONE_NEUTRAL, CUI_TONE_INFO,
                                     CUI_TONE_WARNING, CUI_TONE_TEAL};
        static const char* labels[5] = {"Docs", "Video", "Docs", "Release", "Blog"};
        auto reorder = ccui::reorder(ui, "tasks", g.task_order, 5);
        for (int i = 0; i < 5; ++i) {
            auto item = ccui::reorder_item(ui, i);
            const int t = g.task_order[i];
            ccui::TextOptions title{};
            title.nowrap = true;
            title.width = CUI_FILL;
            ccui::text(ui, tasks[t], &title);
            ccui::BadgeOptions label{};
            label.tone = static_cast<cui_tone>(tones[t]);
            ccui::badge(ui, labels[t], &label);
        }
        if (reorder.end()) ccui::toast(ui, "Order saved");
    }

    section(ui, "Accordion", nullptr);
    cui_card_opts accordion_card{};
    accordion_card.pad_y = 4;
    accordion_card.gap = 0;
    {
        auto card_scope = ccui::card(ui, accordion_card);

        if (auto one = ccui::accordion(ui, "Is it really dependency free?", g.acc[0])) {
            ccui::secondary(ui,
                            "Yes. The core is plain C99. Windows uses Win32, macOS uses Cocoa and "
                            "Linux uses X11. Fonts and icons are embedded.");
        }

        if (auto two = ccui::accordion(ui, "Can I use my own renderer?", g.acc[1])) {
            ccui::secondary(ui,
                            "CUI outputs vertices and draw commands. Port the 60 line shader to "
                            "Vulkan, Metal or Direct3D and you are done.");
        }

        if (auto three = ccui::accordion(ui, "Does it respect reduced motion?", g.acc[2])) {
            ccui::secondary(
                ui,
                "Every animation has a reduced motion path that keeps the final state and feedback.");
        }
    }

    section(ui, "Virtual list", "Ten thousand rows. Only the visible ones are built.");
    cui_card_opts list_card{};
    list_card.pad = 6;
    {
        auto card_scope = ccui::card(ui, list_card);

        int first = 0;
        int last = 0;
        auto list = ccui::virtual_list(ui, "big", 10000, 36, CUI_PX(220), first, last);
        for (int i = first; i < last; ++i) {
            char row_text[64];
            char amount[32];
            const std::uint32_t h = static_cast<std::uint32_t>(i + 1) * 2654435761u;
            std::snprintf(row_text, sizeof row_text, "Invoice 2026-%05d", 10000 - i);
            std::snprintf(amount, sizeof amount, "$%u.%02u", 40u + (h >> 8) % 2400u,
                          (h >> 4) % 100u);

            cui_box line{};
            line.height = CUI_PX(36);
            line.pad_x = 12;
            line.gap = 12;
            {
                auto line_scope = ccui::row(ui, line);
                ccui::icon(ui, CUI_ICON_FILE_TEXT, 16, CUI_COLOR_TEXT_MUTED);

                ccui::TextOptions invoice{};
                invoice.nowrap = true;
                invoice.width = CUI_FILL;
                invoice.tabular = true;
                ccui::text(ui, row_text, &invoice);

                ccui::TextOptions sum{};
                sum.size = 13;
                sum.tabular = true;
                sum.nowrap = true;
                ccui::text(ui, amount, &sum);

                ccui::TextOptions state{};
                state.size = 12;
                state.color = CUI_COLOR_TEXT_MUTED;
                state.nowrap = true;
                state.width = CUI_PX(32);
                ccui::text(ui, (h >> 20) % 5 == 0 ? "Due" : "Paid", &state);
            }
        }
    }
}

void page_charts(ccui::ContextRef ui) {
    static const char* months[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                     "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    static const float revenue[12] = {18, 22, 21, 27, 31, 29, 36, 41, 39, 46, 52, 58};
    static const float costs[12] = {12, 13, 15, 14, 18, 19, 21, 22, 24, 25, 27, 29};

    section(ui, "Line chart", "Hover to inspect values. The crosshair glides between points.");
    {
        auto card_scope = ccui::card(ui);
        cui_series series[2] = {};
        series[0].name = "Revenue";
        series[0].values = revenue;
        series[0].count = 12;
        series[1].name = "Costs";
        series[1].values = costs;
        series[1].count = 12;
        ccui::ChartOptions chart{};
        chart.labels = months;
        chart.label_count = 12;
        chart.area = true;
        chart.smooth = true;
        chart.height = 240;
        chart.format = "$%.0fk";
        ccui::line_chart(ui, "revenue", series, 2, &chart);
    }

    cui_box columns{};
    columns.dir = CUI_GRID;
    columns.columns = 2;
    columns.min_column_width = 260;
    columns.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns);

        cui_box bar_column{};
        bar_column.gap = 12;
        {
            auto bar_column_scope = ccui::column(ui, bar_column);
            section(ui, "Bar chart", nullptr);
            {
                auto card_scope = ccui::card(ui);
                static const float desktop[6] = {42, 51, 38, 64, 58, 71};
                static const float mobile[6] = {28, 33, 30, 41, 46, 49};
                cui_series series[2] = {};
                series[0].name = "Desktop";
                series[0].values = desktop;
                series[0].count = 6;
                series[1].name = "Mobile";
                series[1].values = mobile;
                series[1].count = 6;
                ccui::ChartOptions chart{};
                chart.labels = months;
                chart.label_count = 6;
                chart.height = 200;
                ccui::bar_chart(ui, "visits", series, 2, &chart);
            }
        }

        cui_box donut_column{};
        donut_column.gap = 12;
        {
            auto donut_column_scope = ccui::column(ui, donut_column);
            section(ui, "Donut chart", nullptr);

            cui_card_opts donut_card{};
            donut_card.align = CUI_ALIGN_CENTER;
            {
                auto card_scope = ccui::card(ui, donut_card);
                static const float shares[4] = {46, 27, 17, 10};
                static const char* platforms[4] = {"Windows", "macOS", "Linux", "Other"};
                ccui::ChartOptions chart{};
                chart.height = 180;
                chart.format = "%.0f%%";
                ccui::donut_chart(ui, "platforms", shares, platforms, 4, &chart);
            }
        }
    }

    section(ui, "Dither area chart",
            "Fills made of dots that thin out toward the base; stacked bands keep their own color.");
    {
        auto card_scope = ccui::card(ui);
        static const char* hours[12] = {"00:00", "02:00", "04:00", "06:00", "08:00", "10:00",
                                        "12:00", "14:00", "16:00", "18:00", "20:00", "22:00"};
        static const float api[12] = {22, 19, 17, 21, 30, 38, 41, 37, 34, 39, 33, 26};
        static const float web[12] = {18, 15, 13, 16, 24, 33, 36, 40, 38, 42, 35, 28};
        cui_series series[2] = {};
        series[0].name = "API";
        series[0].values = api;
        series[0].count = 12;
        series[0].color = CUI_COLOR_SERIES(3);
        series[1].name = "Web";
        series[1].values = web;
        series[1].count = 12;
        series[1].color = CUI_COLOR_SERIES(0);
        ccui::ChartOptions chart{};
        chart.labels = hours;
        chart.label_count = 12;
        chart.dither = true;
        chart.stacked = true;
        chart.smooth = true;
        chart.height = 220;
        chart.format = "%.0fk";
        ccui::line_chart(ui, "requests", series, 2, &chart);
    }

    section(ui, "Pattern meter",
            "Each part has a color and a density, so it reads in grayscale too. Hover a part or a legend entry.");
    {
        cui_card_opts meter_card{};
        meter_card.gap = 24;
        auto card_scope = ccui::card(ui, meter_card);
        static const ccui::MeterPart parts[4] = {{"Photos", 81, {}, 0},
                                                 {"Video", 58, {}, 0},
                                                 {"Apps", 41, {}, 0},
                                                 {"Docs", 32, {}, 0}};
        static bool gray = false;
        ccui::PatternMeterOptions meter{};
        meter.total = 256;
        meter.label = "Storage";
        meter.unit = "GB";
        meter.grayscale = gray;
        ccui::pattern_meter(ui, "storage", parts, 4, &meter);
        ccui::checkbox(ui, "Grayscale", gray);
    }

    section(ui, "Stacked bars and gauges", nullptr);
    cui_box columns2{};
    columns2.dir = CUI_GRID;
    columns2.columns = 2;
    columns2.min_column_width = 260;
    columns2.gap = 16;
    {
        auto columns_scope = ccui::box(ui, columns2);

        {
            auto card_scope = ccui::card(ui);
            static const float passed[8] = {112, 124, 131, 128, 140, 152, 149, 161};
            static const float retried[8] = {9, 11, 8, 12, 10, 9, 13, 8};
            static const float failed[8] = {4, 6, 3, 5, 7, 4, 6, 3};
            static const char* weeks[8] = {"W1", "W2", "W3", "W4", "W5", "W6", "W7", "W8"};
            cui_series series[3] = {};
            series[0].name = "Passed";
            series[0].values = passed;
            series[0].count = 8;
            series[1].name = "Retried";
            series[1].values = retried;
            series[1].count = 8;
            series[2].name = "Failed";
            series[2].values = failed;
            series[2].count = 8;
            ccui::ChartOptions chart{};
            chart.labels = weeks;
            chart.label_count = 8;
            chart.stacked = true;
            chart.height = 200;
            ccui::bar_chart(ui, "runs", series, 3, &chart);
        }

        cui_card_opts gauge_card{};
        gauge_card.dir = CUI_ROW;
        gauge_card.gap = 24;
        gauge_card.align = CUI_ALIGN_CENTER;
        {
            auto card_scope = ccui::card(ui, gauge_card);
            ccui::gauge(ui, "CPU", 0.42f, 130);
            ccui::gauge(ui, "Memory", 0.81f, 130);
        }
    }
}

void dialogs(ccui::ContextRef ui, State& g) {
    ccui::DialogOptions edit{};
    edit.description = "Changes are visible to your team.";
    edit.draggable = true;
    edit.resizable = true;
    {
        auto dialog = ccui::dialog(ui, "Edit profile", g.dialog_open, edit);
        if (dialog) {
            ccui::InputOptions name{};
            name.label = "Name";
            ccui::input(ui, "dlg-name", g.name, sizeof g.name, &name);

            ccui::InputOptions email{};
            email.label = "Email";
            email.icon = CUI_ICON_MAIL;
            ccui::input(ui, "dlg-email", g.email, sizeof g.email, &email);

            ccui::toggle(ui, "Public profile", g.wifi);

            auto footer = ccui::dialog_footer(ui);
            if (ccui::button(ui, "Cancel")) g.dialog_open = false;
            ccui::ButtonOptions save{};
            save.variant = CUI_BUTTON_PRIMARY;
            if (ccui::button(ui, "Save changes", &save)) {
                g.dialog_open = false;
                ccui::ToastOptions toast{};
                toast.tone = CUI_TONE_SUCCESS;
                ccui::toast(ui, "Profile updated", &toast);
            }
        }
    }

    ccui::DialogOptions confirm{};
    confirm.description =
        "This removes the project and its history for everyone. You cannot undo this.";
    confirm.width = 400;
    {
        auto dialog = ccui::dialog(ui, "Delete this project?", g.confirm_open, confirm);
        if (dialog) {
            auto footer = ccui::dialog_footer(ui);
            if (ccui::button(ui, "Cancel##confirm")) g.confirm_open = false;
            ccui::ButtonOptions remove{};
            remove.variant = CUI_BUTTON_DANGER;
            if (ccui::button(ui, "Delete project", &remove)) {
                g.confirm_open = false;
                ccui::ToastOptions toast{};
                toast.tone = CUI_TONE_DANGER;
                toast.action = "Undo";
                ccui::toast(ui, "Project deleted", &toast);
            }
        }
    }

    ccui::SheetOptions notifications{};
    notifications.description = "Choose what we tell you about.";
    {
        auto sheet = ccui::sheet(ui, "Notifications", g.sheet_open, notifications);
        if (sheet) {
            ccui::CheckOptions comments{};
            comments.description = "When someone replies to you.";
            ccui::toggle(ui, "Comments", g.newsletter, &comments);

            ccui::CheckOptions mentions{};
            mentions.description = "When someone mentions you.";
            ccui::toggle(ui, "Mentions", g.wifi, &mentions);

            ccui::CheckOptions digest{};
            digest.description = "A summary every Monday.";
            ccui::toggle(ui, "Weekly digest", g.bluetooth, &digest);

            ccui::separator(ui);
            ccui::label(ui, "Recent");

            ccui::ListItemOptions jonas{};
            jonas.avatar = "Jonas Berg";
            jonas.subtitle = "2 minutes ago";
            ccui::list_item(ui, "Jonas commented on Release 1.0", &jonas);

            ccui::ListItemOptions priya{};
            priya.avatar = "Priya Nair";
            priya.subtitle = "1 hour ago";
            ccui::list_item(ui, "Priya invited you to Engines", &priya);
        }
    }

    static const cui_command commands[] = {
        {"Go to Overview", CUI_ICON_LAYOUT_DASHBOARD, "Navigation", nullptr},
        {"Go to Buttons", CUI_ICON_ZAP, "Navigation", nullptr},
        {"Go to Inputs", CUI_ICON_TYPE, "Navigation", nullptr},
        {"Go to Charts", CUI_ICON_CHART_LINE, "Navigation", nullptr},
        {"Toggle dark mode", CUI_ICON_MOON, "Preferences", "Ctrl J"},
        {"Change accent color", CUI_ICON_PALETTE, "Preferences", nullptr},
        {"New project", CUI_ICON_PLUS, "Actions", "Ctrl N"},
        {"Invite teammate", CUI_ICON_USER_PLUS, "Actions", nullptr},
        {"Open settings", CUI_ICON_SETTINGS, "Actions", "Ctrl ,"},
    };
    const int chosen =
        ccui::command_palette(ui, g.palette_open, commands,
                              static_cast<int>(sizeof commands / sizeof commands[0]));
    switch (chosen) {
    case 0: g.page = kOverview; break;
    case 1: g.page = kButtons; break;
    case 2: g.page = kInputs; break;
    case 3: g.page = kCharts; break;
    case 4:
        g.dark = !g.dark;
        ccui::set_theme(ui, g.dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
        break;
    case 5:
        g.accent = (g.accent + 1) % CUI_ACCENT_COUNT;
        ccui::set_accent(ui, static_cast<cui_accent>(g.accent));
        break;
    case 6: g.page = kFeedback; break;
    case 7: g.dialog_open = true; break;
    case 8: g.sheet_open = true; break;
    default: break;
    }
}

} // namespace

void init(State& g) {
    g.page = kOverview;
    std::snprintf(g.name, sizeof g.name, "Maya Okafor");
    std::snprintf(g.email, sizeof g.email, "maya@fieldwork.studio");
    std::snprintf(g.bio, sizeof g.bio,
                  "Mathematician and writer. I like engines that compute and interfaces that stay "
                  "out of the way.");
    g.quantity = 3;
    g.date = cui_date{2026, 11, 14};
    g.color = CUI_RGB(0x7747ff);
    g.newsletter = true;
    g.wifi = true;
    g.plan = 1;
    g.volume = 64;
    g.brightness = 40;
    g.lo = 20;
    g.hi = 75;
    g.rating = 4;
    g.chips[0] = true;
    g.chips[2] = true;
    g.framework = -1;
    g.plan_card = 1;
    std::snprintf(g.tags, sizeof g.tags, "design, c99, native");
    std::snprintf(g.otp, sizeof g.otp, "418");
    g.country = 2;
    g.step = 1;
    g.acc[0] = true;
    g.tree_src = true;
    g.tree_ui = true;
    g.selected_row = 1;
    g.sort.column = 0;
    g.selected_file = 2;
    for (int i = 0; i < 5; ++i) g.task_order[i] = i;
}

void frame(ccui::ContextRef ui, State& g) {
    if (!ccui::wants_keyboard(ui)) {
        if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_K)) g.palette_open = !g.palette_open;
        if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_J)) {
            g.dark = !g.dark;
            ccui::set_theme(ui, g.dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
        }
    }

    /* below 760 points the page list moves into a drawer behind a menu button */
    const bool narrow = ccui::viewport_size(ui).x < 760;
    if (!narrow) g.drawer = false;

    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    root.align = CUI_ALIGN_STRETCH;
    root.bg = CUI_COLOR_BACKGROUND;
    {
        auto root_scope = ccui::row(ui, root);

        if (!narrow) {
            sidebar(ui, g, false);
            ccui::separator(ui);
        }

        cui_scroll_opts main_scroll{};
        main_scroll.id = "main";
        main_scroll.width = CUI_FILL;
        main_scroll.fade_edges = true;
        {
            auto main_scope = ccui::scroll(ui, main_scroll);

            cui_box center{};
            center.justify = CUI_JUSTIFY_CENTER;
            center.align = CUI_ALIGN_START;
            {
                auto center_scope = ccui::row(ui, center);

                cui_box page_box{};
                page_box.width = CUI_FILL;
                page_box.max_width = 920;
                page_box.pad_x = narrow ? 16.0f : 40.0f;
                page_box.pad_top = narrow ? 12.0f : 36.0f;
                page_box.pad_bottom = 64;
                page_box.gap = 20;
                {
                    auto page_scope = ccui::column(ui, page_box);

                    if (narrow) {
                        cui_box bar{};
                        bar.gap = 8;
                        bar.width = CUI_FILL;
                        {
                            auto bar_scope = ccui::row(ui, bar);
                            ccui::ButtonOptions menu{};
                            menu.tooltip = "Components";
                            if (ccui::icon_button(ui, CUI_ICON_MENU, &menu)) g.drawer = true;

                            ccui::TextOptions brand{};
                            brand.font = CUI_FONT_MEDIUM;
                            brand.size = 15;
                            ccui::text(ui, "CUI", &brand);
                        }
                    }

                    if (g.page != kOverview) {
                        cui_box title_box{};
                        title_box.gap = 6;
                        title_box.pad_bottom = 8;
                        {
                            auto title_scope = ccui::column(ui, title_box);
                            ccui::heading(ui,
                                          g.page < kPageCount ? kPageNames[g.page]
                                                              : more_name(g.page - kPageCount),
                                          2);
                        }
                    }

                    if (g.page >= kPageCount) more_page(ui, g.page - kPageCount);

                    switch (g.page) {
                    case kOverview: page_overview(ui, g); break;
                    case kButtons: page_buttons(ui, g); break;
                    case kInputs: page_inputs(ui, g); break;
                    case kSelection: page_selection(ui, g); break;
                    case kNavigation: page_navigation(ui, g); break;
                    case kOverlays: page_overlays(ui, g); break;
                    case kFeedback: page_feedback(ui); break;
                    case kData: page_data(ui, g); break;
                    case kCharts: page_charts(ui); break;
                    default: break;
                    }
                }
            }
        }
    }

    ccui::SheetOptions drawer{};
    drawer.side = CUI_SIDE_LEFT;
    drawer.size = 280;
    if (auto drawer_scope = ccui::sheet(ui, "CUI", g.drawer, drawer)) sidebar(ui, g, true);

    dialogs(ui, g);
}

const char* page_name(int page) {
    return page >= 0 && page < kPageCount ? kPageNames[page] : more_name(page - kPageCount);
}

int page_total() { return kPageCount + more_count(); }

} // namespace gallery
