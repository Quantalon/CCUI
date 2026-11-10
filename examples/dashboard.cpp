/* Metrics dashboard: sidebar, top bar, KPIs, charts and a table.
 * Below 760 points the sidebar becomes a drawer and the panels stack.
 *
 * The CCUI port of CUI/examples/dashboard.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdio>
#include <cstring>

namespace {

struct AppState {
    int nav = 0;
    int range = 1;
    char search[64] = {};
    int page = 0;
    cui_table_sort sort{0, true};
    int selected = 0;
    bool dark = false;
    bool palette = false;
    bool drawer = false;   // the navigation drawer on a narrow window
};

bool compact(ccui::ContextRef ui) { return ccui::viewport_size(ui).x < 760.0f; }

struct Order {
    const char* id;
    const char* customer;
    const char* email;
    const char* date;
    const char* status;
    int tone;
    float amount;
};

const Order kOrders[] = {
    {"#3021", "Nora Lindqvist", "nora@lindqvist.se", "Nov 5", "Paid", CUI_TONE_SUCCESS, 184.20f},
    {"#3020", "Kwame Asante", "kwame@asante.co", "Nov 5", "Pending", CUI_TONE_WARNING, 42.75f},
    {"#3019", "Hana Novak", "hana@novak.cz", "Nov 4", "Paid", CUI_TONE_SUCCESS, 318.40f},
    {"#3018", "Felix Moreau", "felix@moreau.fr", "Nov 4", "Refunded", CUI_TONE_DANGER, 96.00f},
    {"#3017", "Iris Coleman", "iris@coleman.org", "Nov 3", "Paid", CUI_TONE_SUCCESS, 471.15f},
    {"#3016", "Ravi Shah", "ravi@shah.in", "Nov 3", "Paid", CUI_TONE_SUCCESS, 1236.80f},
};

void nav_items(ccui::ContextRef ui, AppState& s) {
    static const char* items[] = {"Overview", "Orders", "Customers", "Products", "Analytics",
                                  "Settings"};
    static const char* icons[] = {CUI_ICON_LAYOUT_DASHBOARD, CUI_ICON_SHOPPING_CART, CUI_ICON_USERS,
                                  CUI_ICON_PACKAGE, CUI_ICON_CHART_BAR, CUI_ICON_SETTINGS};
    static const char* badges[] = {nullptr, "12", nullptr, nullptr, nullptr, nullptr};
    for (int i = 0; i < 6; ++i) {
        ccui::NavOptions item{};
        item.icon = icons[i];
        item.selected = s.nav == i;
        item.badge = badges[i];
        if (ccui::nav_item(ui, items[i], &item)) {
            s.nav = i;
            s.drawer = false;
        }
    }
}

void sidebar(ccui::ContextRef ui, AppState& s) {
    cui_box sidebar_opts{};
    sidebar_opts.width = CUI_PX(232);
    sidebar_opts.height = CUI_FILL;
    sidebar_opts.bg = CUI_COLOR_SURFACE_MUTED;
    sidebar_opts.pad = 12.0f;
    sidebar_opts.gap = 2.0f;
    {
        auto sidebar_scope = ccui::column(ui, sidebar_opts);

        cui_box brand{};
        brand.gap = 10.0f;
        brand.pad_x = 8.0f;
        brand.pad_top = 6.0f;
        brand.pad_bottom = 16.0f;
        {
            auto brand_scope = ccui::row(ui, brand);

            cui_box logo{};
            logo.width = CUI_PX(26);
            logo.height = CUI_PX(26);
            logo.radius = 7.0f;
            logo.bg = CUI_COLOR_FOREGROUND;
            logo.dir = CUI_STACK;
            logo.align = CUI_ALIGN_CENTER;
            logo.justify = CUI_JUSTIFY_CENTER;
            {
                auto logo_scope = ccui::box(ui, logo);

                ccui::TextOptions mark{};
                mark.font = CUI_FONT_DISPLAY;
                mark.size = 14.0f;
                mark.color = CUI_COLOR_BACKGROUND;
                ccui::text(ui, "L", &mark);
            }

            ccui::TextOptions name{};
            name.font = CUI_FONT_MEDIUM;
            name.size = 15.0f;
            name.nowrap = true;
            ccui::text(ui, "Larkspur Supply", &name);
        }

        nav_items(ui, s);

        ccui::spacer(ui);

        cui_card_opts payout{};
        payout.pad = 16.0f;
        payout.gap = 10.0f;
        {
            auto payout_scope = ccui::card(ui, payout);

            ccui::TextOptions caption{};
            caption.size = 12.0f;
            caption.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui, "Next payout", &caption);

            ccui::TextOptions amount{};
            amount.font = CUI_FONT_DISPLAY;
            amount.size = 20.0f;
            amount.tabular = true;
            ccui::text(ui, "$4,812.30", &amount);

            ccui::text(ui, "To the account ending 4417 on Nov 8.", &caption);
        }
    }
}

void topbar(ccui::ContextRef ui, AppState& s) {
    const bool narrow = compact(ui);

    cui_box bar{};
    bar.gap = narrow ? 8.0f : 12.0f;
    bar.pad_x = narrow ? 12.0f : 32.0f;
    bar.pad_y = 14.0f;
    bar.width = CUI_FILL;
    {
        auto bar_scope = ccui::row(ui, bar);

        if (narrow) {
            ccui::ButtonOptions menu_button{};
            menu_button.tooltip = "Menu";
            if (ccui::icon_button(ui, CUI_ICON_MENU, &menu_button)) s.drawer = true;
        }

        cui_box search_box{};
        search_box.width = CUI_GROW(4);
        search_box.max_width = 320.0f;
        {
            auto search_scope = ccui::box(ui, search_box);

            ccui::InputOptions search{};
            search.placeholder = "Search orders, customers";
            ccui::search(ui, "search", s.search, &search);
        }

        ccui::spacer(ui);

        const bool dark = ccui::theme_mode(ui) == CUI_THEME_DARK;
        ccui::ButtonOptions theme_button{};
        theme_button.tooltip = "Toggle theme";
        if (ccui::icon_button(ui, dark ? CUI_ICON_SUN : CUI_ICON_MOON, &theme_button)) {
            s.dark = ccui::theme_mode(ui) != CUI_THEME_DARK;
            ccui::set_theme(ui, s.dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
        }

        ccui::ButtonOptions notifications{};
        notifications.tooltip = "Notifications";
        ccui::icon_button(ui, CUI_ICON_BELL, &notifications);

        ccui::MenuOptions account{};
        account.icon = CUI_ICON_CIRCLE_USER;
        account.variant = CUI_BUTTON_GHOST;
        account.placement = CUI_PLACE_BOTTOM_END;
        auto account_scope = ccui::menu(ui, "Account", account);
        if (account_scope) {
            ccui::menu_label(ui, "nora@larkspur.co");

            ccui::MenuItemOptions profile{};
            profile.icon = CUI_ICON_USER;
            ccui::menu_item(ui, "Profile", &profile);

            ccui::MenuItemOptions billing{};
            billing.icon = CUI_ICON_CREDIT_CARD;
            ccui::menu_item(ui, "Billing", &billing);

            ccui::MenuItemOptions shortcuts{};
            shortcuts.icon = CUI_ICON_KEYBOARD;
            shortcuts.shortcut = "?";
            ccui::menu_item(ui, "Keyboard shortcuts", &shortcuts);

            ccui::menu_separator(ui);

            ccui::MenuItemOptions logout{};
            logout.icon = CUI_ICON_LOG_OUT;
            ccui::menu_item(ui, "Log out", &logout);
        }
    }
}

void kpi(ccui::ContextRef ui, const char* label, const char* value, const char* change, bool good) {
    cui_box kpi_column{};
    kpi_column.width = CUI_GROW(1);
    kpi_column.pad_x = 22.0f;
    kpi_column.gap = 6.0f;
    {
        auto kpi_scope = ccui::column(ui, kpi_column);

        ccui::TextOptions caption{};
        caption.size = 13.0f;
        caption.color = CUI_COLOR_TEXT_SECONDARY;
        ccui::text(ui, label, &caption);

        /* The figures roll when the range changes. */
        ccui::TextFxOptions figure{};
        figure.font = CUI_FONT_DISPLAY;
        figure.size = 26.0f;
        ccui::number_roll(ui, label, value, &figure);

        ccui::TextOptions delta{};
        delta.size = 12.0f;
        delta.color = good ? CUI_COLOR_SUCCESS : CUI_COLOR_DANGER;
        ccui::text(ui, change, &delta);
    }
}

void content(ccui::ContextRef ui, AppState& s) {
    static const float rev_values[] = {31.0f, 34.0f, 33.0f, 38.0f, 42.0f, 40.0f,
                                       46.0f, 52.0f, 49.0f, 55.0f, 61.0f, 64.0f};
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

    const bool narrow = compact(ui);

    cui_box header{};
    header.gap = 12.0f;
    header.wrap = true;
    header.width = CUI_FILL;
    {
        auto header_scope = ccui::row(ui, header);

        cui_box title{};
        title.gap = 4.0f;
        title.width = CUI_FILL;
        title.min_width = 220.0f;
        {
            auto title_scope = ccui::column(ui, title);
            ccui::heading(ui, "Overview", 2);
            ccui::secondary(ui, "November 1 to 30, all channels");
        }

        static const char* ranges[] = {"7 days", "30 days", "12 months"};
        ccui::SegmentedOptions range_opts{};
        range_opts.size = CUI_SIZE_SM;
        ccui::segmented(ui, "range", ranges, 3, s.range, &range_opts);

        ccui::ButtonOptions export_button{};
        export_button.icon = CUI_ICON_DOWNLOAD;
        export_button.size = CUI_SIZE_SM;
        ccui::button(ui, "Export", &export_button);
    }

    /* One strip of figures rather than four look-alike cards; the chart below
     * carries the trend. */
    cui_card_opts strip{};
    strip.dir = CUI_ROW;
    strip.gap = 0.0f;
    strip.pad = 0.0f;
    {
        auto strip_scope = ccui::card(ui, strip);

        static const char* rev[] = {"$15,830", "$64,210", "$702,480"};
        static const char* ord[] = {"318", "1,286", "14,903"};
        static const char* conv[] = {"4.3%", "4.1%", "3.8%"};
        static const char* ref[] = {"1.5%", "1.7%", "2.0%"};
        static const char* since[] = {"on last week", "on October", "on last year"};
        const int k = s.range;
        char c1[48];
        char c2[48];
        std::snprintf(c1, sizeof c1, "%s %s", k == 2 ? "+31.0%" : k ? "+12.4%" : "+3.1%",
                      since[k]);
        std::snprintf(c2, sizeof c2, "%s %s", k == 2 ? "+22.6%" : k ? "+7.3%" : "+1.9%",
                      since[k]);

        /* Without room for four figures in a strip, two per line and no hairlines. */
        const float room = ccui::viewport_size(ui).x - (narrow ? 32.0f : 297.0f);
        const bool two = room < 720.0f;
        cui_box figures{};
        figures.dir = two ? CUI_GRID : CUI_ROW;
        figures.columns = 2;
        figures.width = CUI_FILL;
        figures.gap = two ? 20.0f : 0.0f;
        figures.pad_y = two ? 4.0f : 0.0f;
        {
            auto figures_scope = ccui::box(ui, figures);

            kpi(ui, "Revenue", rev[k], c1, true);
            if (!two) ccui::separator(ui);
            kpi(ui, "Orders", ord[k], c2, true);
            if (!two) ccui::separator(ui);
            kpi(ui, "Conversion", conv[k], k == 2 ? "+0.6 pts" : k ? "+0.4 pts" : "+0.2 pts",
                true);
            if (!two) ccui::separator(ui);
            kpi(ui, "Refund rate", ref[k],
                k == 2 ? "-0.3 pts, fewer returns"
                       : k ? "-0.6 pts, fewer returns" : "-0.2 pts, fewer returns",
                true);
        }
    }

    cui_box charts{};
    charts.gap = 16.0f;
    charts.align = CUI_ALIGN_STRETCH;
    charts.wrap = true;
    charts.width = CUI_FILL;
    {
        auto charts_scope = ccui::row(ui, charts);

        cui_card_opts revenue_card{};
        revenue_card.gap = 16.0f;
        revenue_card.width = CUI_GROW(2);
        revenue_card.min_width = 300.0f;
        {
            auto card_scope = ccui::card(ui, revenue_card);

            {
                auto heading_row = ccui::row(ui);

                cui_box heading_column{};
                heading_column.gap = 2.0f;
                heading_column.width = CUI_FILL;
                {
                    auto column_scope = ccui::column(ui, heading_column);
                    ccui::label(ui, "Revenue");

                    ccui::TextOptions compared{};
                    compared.size = 12.0f;
                    compared.color = CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, "Compared with last year", &compared);
                }

                ccui::BadgeOptions growth{};
                growth.tone = CUI_TONE_SUCCESS;
                growth.icon = CUI_ICON_TRENDING_UP;
                ccui::badge(ui, "+18%", &growth);
            }

            static const float last[] = {24.0f, 26.0f, 27.0f, 29.0f, 31.0f, 30.0f,
                                         34.0f, 36.0f, 35.0f, 39.0f, 41.0f, 44.0f};
            cui_series series[2]{};
            series[0].name = "This year";
            series[0].values = rev_values;
            series[0].count = 12;
            series[1].name = "Last year";
            series[1].values = last;
            series[1].count = 12;

            cui_chart_opts opts{};
            opts.labels = months;
            opts.label_count = 12;
            opts.area = true;
            opts.smooth = true;
            opts.height = 230.0f;
            opts.format = "$%.0fk";
            cui_line_chart_ex(ui.get(), "rev", series, 2, &opts);
        }

        cui_card_opts source_card{};
        source_card.gap = 16.0f;
        source_card.width = CUI_GROW(1);
        source_card.min_width = 260.0f;
        {
            auto card_scope = ccui::card(ui, source_card);

            cui_box source_heading{};
            source_heading.gap = 2.0f;
            {
                auto heading_scope = ccui::column(ui, source_heading);
                ccui::label(ui, "Where orders come from");

                ccui::TextOptions share{};
                share.size = 12.0f;
                share.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "Share of November orders", &share);
            }

            static const float src[] = {42.0f, 26.0f, 18.0f, 14.0f};
            static const char* names[] = {"Search", "Direct", "Social", "Email"};
            cui_box donut_box{};
            donut_box.width = CUI_FILL;
            donut_box.height = CUI_FILL;
            donut_box.justify = CUI_JUSTIFY_CENTER;
            {
                auto donut_scope = ccui::column(ui, donut_box);

                cui_chart_opts opts{};
                opts.height = 170.0f;
                opts.format = "%.0f%%";
                cui_donut_chart_ex(ui.get(), "src", src, names, 4, &opts);
            }
        }
    }

    cui_card_opts orders_card{};
    orders_card.gap = 14.0f;
    {
        auto card_scope = ccui::card(ui, orders_card);

        {
            auto orders_heading = ccui::row(ui);

            cui_box orders_heading_column{};
            orders_heading_column.gap = 2.0f;
            orders_heading_column.width = CUI_FILL;
            {
                auto column_scope = ccui::column(ui, orders_heading_column);
                ccui::label(ui, "Recent orders");

                ccui::TextOptions newest{};
                newest.size = 12.0f;
                newest.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "Newest first", &newest);
            }

            ccui::ButtonOptions view_all{};
            view_all.variant = CUI_BUTTON_GHOST;
            view_all.icon_right = CUI_ICON_ARROW_RIGHT;
            view_all.size = CUI_SIZE_SM;
            ccui::button(ui, "View all", &view_all);
        }

        {
            cui_table_column cols[] = {
                {"Order", CUI_PX(90), CUI_TEXT_LEFT, true},
                {"Customer", CUI_FILL, CUI_TEXT_LEFT, true},
                {"Date", CUI_PX(90), CUI_TEXT_LEFT, false},
                {"Status", CUI_PX(120), CUI_TEXT_LEFT, true},
                {"Amount", CUI_PX(110), CUI_TEXT_RIGHT, true},
            };
            cui_table_opts table_opts{};
            table_opts.sort = &s.sort;
            table_opts.selectable = true;
            auto table_scope = ccui::table(ui, "orders", cols, 5, &table_opts);
            if (table_scope) {
                for (int i = 0; i < 6; ++i) {
                    const Order& o = kOrders[i];
                    if (s.search[0] && !std::strstr(o.customer, s.search) &&
                        !std::strstr(o.id, s.search))
                        continue;
                    if (ccui::table_row(ui, s.selected == i)) s.selected = i;
                    ccui::table_cell_text(ui, o.id);
                    ccui::table_cell(ui);

                    ccui::AvatarOptions avatar{};
                    avatar.size = 28.0f;
                    ccui::avatar(ui, o.customer, &avatar);

                    cui_box customer_column{};
                    customer_column.gap = 0.0f;
                    customer_column.width = CUI_FILL;
                    {
                        auto column_scope = ccui::column(ui, customer_column);

                        ccui::TextOptions customer{};
                        customer.font = CUI_FONT_MEDIUM;
                        customer.nowrap = true;
                        ccui::text(ui, o.customer, &customer);

                        ccui::TextOptions email{};
                        email.size = 12.0f;
                        email.color = CUI_COLOR_TEXT_SECONDARY;
                        email.nowrap = true;
                        ccui::text(ui, o.email, &email);
                    }

                    ccui::table_cell_text(ui, o.date);
                    ccui::table_cell(ui);

                    ccui::BadgeOptions status{};
                    status.tone = static_cast<cui_tone>(o.tone);
                    status.dot = true;
                    ccui::badge(ui, o.status, &status);

                    ccui::table_cell_textf(ui, "$%.2f", static_cast<double>(o.amount));
                }
            }
        }

        cui_box footer{};
        footer.wrap = true;
        footer.gap = 8.0f;
        footer.width = CUI_FILL;
        {
            auto footer_scope = ccui::row(ui, footer);

            cui_box showing_box{};
            showing_box.width = CUI_FILL;
            showing_box.min_width = 200.0f;
            {
                auto showing_scope = ccui::box(ui, showing_box);

                ccui::TextOptions showing{};
                showing.size = 12.0f;
                showing.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "Showing 1 to 6 of 1,286 orders", &showing);
            }

            ccui::pagination(ui, "pages", s.page, 215);
        }
    }
}

void frame(ccui::ContextRef ui, AppState& s) {
    if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_K)) s.palette = true;

    const bool narrow = compact(ui);
    if (!narrow) s.drawer = false;

    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    root.align = CUI_ALIGN_STRETCH;
    root.bg = CUI_COLOR_BACKGROUND;
    {
        auto root_scope = ccui::row(ui, root);

        if (!narrow) {
            sidebar(ui, s);
            ccui::separator(ui);
        }

        cui_box main_column{};
        main_column.width = CUI_FILL;
        {
            auto main_scope = ccui::column(ui, main_column);

            topbar(ui, s);
            ccui::separator(ui);

            cui_scroll_opts scroll{};
            scroll.id = "content";
            scroll.pad = narrow ? 16.0f : 32.0f;
            scroll.gap = narrow ? 16.0f : 24.0f;
            scroll.fade_edges = true;
            {
                auto scroll_scope = ccui::scroll(ui, scroll);
                content(ui, s);
            }
        }
    }

    {
        ccui::SheetOptions sheet{};
        sheet.side = CUI_SIDE_LEFT;
        sheet.size = 280.0f;
        auto sheet_scope = ccui::sheet(ui, "Larkspur Supply", s.drawer, sheet);
        if (sheet_scope) nav_items(ui, s);
    }

    static const cui_command cmds[] = {
        {"Create order", CUI_ICON_PLUS, "Actions", "Ctrl N"},
        {"Add customer", CUI_ICON_USER_PLUS, "Actions", nullptr},
        {"Export report", CUI_ICON_DOWNLOAD, "Actions", nullptr},
        {"Go to analytics", CUI_ICON_CHART_BAR, "Navigation", nullptr},
    };
    const int chosen = ccui::command_palette(ui, s.palette, cmds, 4);
    if (chosen >= 0) {
        ccui::ToastOptions toast{};
        toast.tone = CUI_TONE_SUCCESS;
        ccui::toast(ui, cmds[chosen].title, &toast);
    }
}

}  // namespace

int main() {
    AppState state;

    cui_app_desc desc{};
    desc.title = "Larkspur Dashboard";
    desc.width = 1360;
    desc.height = 900;
    desc.accent = CUI_ACCENT_BLUE;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
