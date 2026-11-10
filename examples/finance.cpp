/* Personal finance: top navigation, a balance chart, a painted payment card,
 * budgets, savings goals and recent transactions. Dark by default. The cards
 * wrap onto new lines as the window narrows; on a phone the tabs get a line
 * of their own.
 *
 * This is the CCUI port of CUI/examples/finance.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdio>

namespace {

struct AppState {
    int tab = 0;
    int range = 0;
    int card = 0;
    bool frozen = false;
    bool palette = false;
    char search[64] = {};
};

struct Txn {
    const char* merchant;
    const char* category;
    const char* icon;
    const char* when;
    float amount;
    cui_tone tone;
};

const Txn txns[] = {
    {"Salary", "Income", CUI_ICON_BRIEFCASE, "Today, 09:12", 6200.00f, CUI_TONE_SUCCESS},
    {"Blue Bottle", "Coffee", CUI_ICON_GIFT, "Today, 08:40", -6.50f, CUI_TONE_WARNING},
    {"Fieldnotes Rent", "Housing", CUI_ICON_BUILDING_2, "Yesterday", -1850.00f, CUI_TONE_INFO},
    {"Night Market", "Groceries", CUI_ICON_SHOPPING_CART, "Yesterday", -84.20f, CUI_TONE_TEAL},
    {"Cloud Storage", "Subscriptions", CUI_ICON_CLOUD, "Nov 3", -9.99f, CUI_TONE_VIOLET},
    {"Transfer from Sam", "Transfer", CUI_ICON_ARROW_DOWN, "Nov 2", 120.00f, CUI_TONE_SUCCESS},
};
constexpr int kTxnCount = static_cast<int>(sizeof txns / sizeof txns[0]);

struct Budget {
    const char* name;
    const char* icon;
    float used;
    float total;
};

/* --- the payment card ---------------------------------------------------- */

struct CardPaint {
    bool frozen;
};

void paint_card(cui_ctx* ui, cui_rect r, void* user) {
    auto* c = static_cast<CardPaint*>(user);
    const ccui::ContextRef ctx(ui);
    cui_corners rad = CUI_CORNERS(18.0f);
    cui_draw_shadow(ui, r, rad, 32.0f, -6.0f, cui_vec2{0.0f, 16.0f}, CUI_RGBA(0x00000080));
    cui_draw_rect_gradient(ui, r, rad, CUI_RGB(0x1f6f5c), CUI_RGB(0x0b2a24));
    {
        auto clip = ccui::clip(ctx, r);
        /* printed rings, like the guilloche on a real card; no glow */
        cui_draw_arc(ui, cui_vec2{r.x + r.w * 0.92f, r.y + r.h * 1.05f}, r.h * 0.75f, 0.0f, 6.2831853f, 1.0f,
                     CUI_RGBA(0xffffff1c));
        cui_draw_arc(ui, cui_vec2{r.x + r.w * 0.92f, r.y + r.h * 1.05f}, r.h * 0.55f, 0.0f, 6.2831853f, 1.0f,
                     CUI_RGBA(0xffffff14));
    }
    cui_draw_rect_border(ui, r, rad, CUI_TRANSPARENT, CUI_RGBA(0xffffff22), 1.0f);

    const cui_color white = CUI_RGB(0xffffff);
    const cui_color soft = CUI_RGBA(0xffffffb0);
    cui_draw_text(ui, CUI_FONT_DISPLAY, 17.0f, cui_vec2{r.x + 24.0f, r.y + 22.0f}, white, "Halden", -1);
    cui_draw_icon(ui, CUI_ICON_WIFI, cui_rect{r.x + r.w - 48.0f, r.y + 16.0f, 28.0f, 28.0f}, 18.0f, soft);
    /* chip */
    cui_rect chip{r.x + 24.0f, r.y + r.h * 0.40f, 40.0f, 30.0f};
    cui_draw_rect_gradient(ui, chip, CUI_CORNERS(6.0f), CUI_RGB(0xf3d58a), CUI_RGB(0xb8913f));
    cui_draw_line(ui, cui_vec2{chip.x, chip.y + 15.0f}, cui_vec2{chip.x + 40.0f, chip.y + 15.0f}, 1.0f,
                  CUI_RGBA(0x00000040));
    cui_draw_line(ui, cui_vec2{chip.x + 14.0f, chip.y}, cui_vec2{chip.x + 14.0f, chip.y + 30.0f}, 1.0f,
                  CUI_RGBA(0x00000040));
    cui_draw_line(ui, cui_vec2{chip.x + 26.0f, chip.y}, cui_vec2{chip.x + 26.0f, chip.y + 30.0f}, 1.0f,
                  CUI_RGBA(0x00000040));
    cui_draw_text(ui, CUI_FONT_MONO, 17.0f, cui_vec2{r.x + 24.0f, r.y + r.h - 64.0f}, white,
                  "4821  ••••  ••••  0937", -1);
    cui_draw_text(ui, CUI_FONT_BODY, 12.0f, cui_vec2{r.x + 24.0f, r.y + r.h - 34.0f}, soft, "MARA QUINN", -1);
    cui_draw_text(ui, CUI_FONT_BODY, 12.0f, cui_vec2{r.x + r.w * 0.5f, r.y + r.h - 34.0f}, soft, "09 / 29", -1);
    cui_draw_text(ui, CUI_FONT_MEDIUM, 13.0f, cui_vec2{r.x + r.w - 66.0f, r.y + r.h - 40.0f}, white, "DEBIT", -1);
    if (c->frozen) {
        cui_draw_rect(ui, r, rad, CUI_RGBA(0x0a0f0ec0));
        cui_draw_icon(ui, CUI_ICON_LOCK, r, 28.0f, white);
    }
}

/* --- pieces --------------------------------------------------------------- */

bool compact(ccui::ContextRef ui) {
    return ccui::viewport_size(ui).x < 900.0f;
}

void topbar(ccui::ContextRef ui, AppState& s) {
    static const char* tabs[] = {"Overview", "Accounts", "Payments", "Cards", "Insights"};
    const bool narrow = compact(ui);

    cui_box bar{};
    bar.width = CUI_FILL;
    bar.pad_x = narrow ? 16.0f : 32.0f;
    bar.pad_top = 14.0f;
    bar.gap = narrow ? 12.0f : 28.0f;
    bar.align = CUI_ALIGN_CENTER;
    {
        auto bar_scope = ccui::row(ui, bar);

        cui_box brand{};
        brand.gap = 10.0f;
        brand.align = CUI_ALIGN_CENTER;
        {
            auto brand_scope = ccui::row(ui, brand);

            cui_box mark{};
            mark.width = CUI_PX(26);
            mark.height = CUI_PX(26);
            mark.radius = 13.0f;
            mark.bg = CUI_COLOR_ACCENT;
            mark.dir = CUI_STACK;
            mark.align = CUI_ALIGN_CENTER;
            mark.justify = CUI_JUSTIFY_CENTER;
            {
                auto mark_scope = ccui::box(ui, mark);
                ccui::TextOptions letter{};
                letter.font = CUI_FONT_DISPLAY;
                letter.size = 15.0f;
                letter.color = CUI_COLOR_ACCENT_FOREGROUND;
                ccui::text(ui, "h", &letter);
            }

            ccui::TextOptions name{};
            name.font = CUI_FONT_DISPLAY;
            name.size = 17.0f;
            ccui::text(ui, "Halden", &name);
        }

        if (!narrow) ccui::tabs(ui, "nav", tabs, 5, s.tab);
        ccui::spacer(ui);

        cui_box search_box{};
        search_box.width = CUI_GROW(4);
        search_box.max_width = 220.0f;
        {
            auto search_scope = ccui::box(ui, search_box);
            ccui::InputOptions search_opts{};
            search_opts.placeholder = "Search";
            ccui::search(ui, "search", s.search, &search_opts);
        }

        ccui::ButtonOptions bell{};
        bell.tooltip = "Notifications";
        ccui::icon_button(ui, CUI_ICON_BELL, &bell);

        ccui::AvatarOptions avatar_opts{};
        avatar_opts.size = 32.0f;
        avatar_opts.status = "online";
        ccui::avatar(ui, "Mara Quinn", &avatar_opts);
    }

    if (narrow) {
        cui_box tabs_row{};
        tabs_row.width = CUI_FILL;
        tabs_row.pad_x = 16.0f;
        tabs_row.pad_top = 6.0f;
        auto tabs_scope = ccui::box(ui, tabs_row);
        ccui::tabs(ui, "nav", tabs, 5, s.tab);
    }
}

void balance_card(ccui::ContextRef ui, AppState& s) {
    static const char* months[] = {"Dec", "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov"};
    static const float balance[] = {31.2f, 32.8f, 32.1f, 34.6f, 36.0f, 35.2f,
                                    38.4f, 40.1f, 39.3f, 42.8f, 45.1f, 48.2f};
    static const float spent[] = {4.1f, 3.8f, 4.4f, 3.9f, 4.2f, 4.6f,
                                  3.7f, 4.0f, 4.5f, 3.6f, 3.9f, 3.4f};

    cui_card_opts card{};
    card.gap = 18.0f;
    card.width = CUI_GROW(2);
    card.min_width = 300.0f;
    {
        auto card_scope = ccui::card(ui, card);

        cui_box header{};
        header.width = CUI_FILL;
        header.align = CUI_ALIGN_START;
        header.wrap = true;
        header.gap = 12.0f;
        {
            auto header_scope = ccui::row(ui, header);

            cui_box summary{};
            summary.gap = 6.0f;
            summary.width = CUI_FILL;
            summary.min_width = 240.0f;
            {
                auto summary_scope = ccui::column(ui, summary);

                ccui::TextOptions caption{};
                caption.size = 13.0f;
                caption.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "Total balance", &caption);

                cui_box total_row{};
                total_row.gap = 12.0f;
                total_row.align = CUI_ALIGN_CENTER;
                {
                    auto total_scope = ccui::row(ui, total_row);

                    ccui::TextOptions total{};
                    total.font = CUI_FONT_DISPLAY;
                    total.size = 38.0f;
                    total.tabular = true;
                    ccui::text(ui, "$48,250.32", &total);

                    ccui::BadgeOptions change{};
                    change.tone = CUI_TONE_SUCCESS;
                    change.icon = CUI_ICON_TRENDING_UP;
                    ccui::badge(ui, "+6.9%", &change);
                }

                ccui::TextOptions since{};
                since.size = 13.0f;
                since.color = CUI_COLOR_TEXT_MUTED;
                ccui::text(ui, "+$3,104 since last month across 4 accounts", &since);
            }

            const char* ranges[] = {"1M", "6M", "1Y", "All"};
            ccui::SegmentedOptions range{};
            range.size = CUI_SIZE_SM;
            ccui::segmented(ui, "range", ranges, 4, s.range, &range);
        }

        /* The C example also fills a second series and draws only the first. */
        cui_series series[2] = {};
        series[0].name = "Balance";
        series[0].values = balance;
        series[0].count = 12;
        series[1].name = "Spending";
        series[1].values = spent;
        series[1].count = 12;

        cui_chart_opts chart{};
        chart.labels = months;
        chart.label_count = 12;
        chart.area = true;
        chart.smooth = true;
        chart.height = 236.0f;
        chart.format = "$%.0fk";
        chart.no_legend = true;
        cui_line_chart_ex(ui.get(), "balance", series, 1, &chart);
        (void)series[1];
    }
}

void card_panel(ccui::ContextRef ui, AppState& s) {
    cui_card_opts card{};
    card.gap = 18.0f;
    card.width = CUI_GROW(1);
    card.min_width = 280.0f;
    {
        auto card_scope = ccui::card(ui, card);

        cui_box header{};
        header.width = CUI_FILL;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            ccui::label(ui, "My cards");
            ccui::spacer(ui);

            ccui::ButtonOptions add{};
            add.icon = CUI_ICON_PLUS;
            add.size = CUI_SIZE_SM;
            add.variant = CUI_BUTTON_GHOST;
            ccui::button(ui, "Add", &add);
        }

        CardPaint paint{};
        paint.frozen = s.frozen;
        cui_canvas(ui.get(), "card", CUI_FILL, CUI_PX(200), paint_card, &paint, sizeof paint);

        cui_box actions{};
        actions.dir = CUI_GRID;
        actions.columns = 3;
        actions.gap = 10.0f;
        actions.width = CUI_FILL;
        {
            auto actions_scope = ccui::box(ui, actions);

            static const char* labels[] = {"Send", "Request", "Top up"};
            static const char* icons[] = {CUI_ICON_ARROW_UP_RIGHT, CUI_ICON_ARROW_DOWN, CUI_ICON_PLUS};
            for (int i = 0; i < 3; ++i) {
                ccui::ButtonOptions action{};
                action.icon = icons[i];
                action.full_width = true;
                ccui::button(ui, labels[i], &action);
            }
        }

        cui_box freeze_row{};
        freeze_row.width = CUI_FILL;
        freeze_row.gap = 12.0f;
        freeze_row.align = CUI_ALIGN_CENTER;
        {
            auto freeze_scope = ccui::row(ui, freeze_row);

            cui_box freeze_text{};
            freeze_text.gap = 2.0f;
            freeze_text.width = CUI_FILL;
            {
                auto text_scope = ccui::column(ui, freeze_text);

                ccui::TextOptions title{};
                title.font = CUI_FONT_MEDIUM;
                title.size = 13.0f;
                ccui::text(ui, "Freeze card", &title);

                ccui::TextOptions description{};
                description.size = 12.0f;
                description.color = CUI_COLOR_TEXT_MUTED;
                ccui::text(ui, "Block new payments instantly", &description);
            }

            ccui::toggle(ui, "##freeze", s.frozen);
        }
    }
}

void spending_card(ccui::ContextRef ui) {
    cui_card_opts card{};
    card.gap = 20.0f;
    card.width = CUI_GROW(1);
    card.min_width = 260.0f;
    {
        auto card_scope = ccui::card(ui, card);

        cui_box header{};
        header.width = CUI_FILL;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            cui_box titles{};
            titles.gap = 2.0f;
            titles.width = CUI_FILL;
            {
                auto titles_scope = ccui::column(ui, titles);

                ccui::label(ui, "Spending");

                ccui::TextOptions subtitle{};
                subtitle.size = 12.0f;
                subtitle.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "November, by category", &subtitle);
            }

            ccui::MenuOptions options{};
            options.icon = CUI_ICON_ELLIPSIS;
            options.icon_only = true;
            options.variant = CUI_BUTTON_GHOST;
            options.placement = CUI_PLACE_BOTTOM_END;
            {
                auto menu_scope = ccui::menu(ui, "Options", options);
                if (menu_scope) {
                    ccui::MenuItemOptions export_csv{};
                    export_csv.icon = CUI_ICON_DOWNLOAD;
                    ccui::menu_item(ui, "Export CSV", &export_csv);

                    ccui::MenuItemOptions edit{};
                    edit.icon = CUI_ICON_TAG;
                    ccui::menu_item(ui, "Edit categories", &edit);
                }
            }
        }

        static const float vals[] = {1850.0f, 640.0f, 420.0f, 310.0f};
        static const char* names[] = {"Housing", "Groceries", "Dining", "Other"};
        cui_chart_opts chart{};
        chart.height = 150.0f;
        chart.format = "$%.0f";
        cui_donut_chart_ex(ui.get(), "spend", vals, names, 4, &chart);
    }
}

void budgets_card(ccui::ContextRef ui) {
    static const Budget budgets[] = {
        {"Groceries", CUI_ICON_SHOPPING_CART, 640.0f, 800.0f},
        {"Dining out", CUI_ICON_GIFT, 420.0f, 400.0f},
        {"Transport", CUI_ICON_MAP_PIN, 96.0f, 250.0f},
        {"Entertainment", CUI_ICON_MUSIC, 186.0f, 200.0f},
    };

    cui_card_opts card{};
    card.gap = 16.0f;
    card.width = CUI_GROW(1);
    card.min_width = 260.0f;
    {
        auto card_scope = ccui::card(ui, card);

        cui_box header{};
        header.width = CUI_FILL;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            cui_box titles{};
            titles.gap = 2.0f;
            titles.width = CUI_FILL;
            {
                auto titles_scope = ccui::column(ui, titles);

                ccui::label(ui, "Budgets");

                ccui::TextOptions subtitle{};
                subtitle.size = 12.0f;
                subtitle.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "12 days left this month", &subtitle);
            }

            ccui::ButtonOptions edit{};
            edit.size = CUI_SIZE_SM;
            edit.variant = CUI_BUTTON_GHOST;
            ccui::button(ui, "Edit", &edit);
        }

        for (int i = 0; i < 4; ++i) {
            auto budget_id = ccui::id_scope(ui, i);

            cui_box entry{};
            entry.gap = 8.0f;
            entry.width = CUI_FILL;
            {
                auto entry_scope = ccui::column(ui, entry);

                cui_box line{};
                line.width = CUI_FILL;
                line.gap = 8.0f;
                line.align = CUI_ALIGN_CENTER;
                {
                    auto line_scope = ccui::row(ui, line);

                    ccui::icon(ui, budgets[i].icon, 14.0f, CUI_COLOR_TEXT_SECONDARY);

                    ccui::TextOptions name{};
                    name.size = 13.0f;
                    name.width = CUI_FILL;
                    name.nowrap = true;
                    ccui::text(ui, budgets[i].name, &name);

                    char amounts[48];
                    std::snprintf(amounts, sizeof amounts, "$%.0f / $%.0f",
                                  static_cast<double>(budgets[i].used),
                                  static_cast<double>(budgets[i].total));
                    ccui::TextOptions amount{};
                    amount.size = 12.0f;
                    amount.tabular = true;
                    amount.color =
                        budgets[i].used > budgets[i].total ? CUI_COLOR_DANGER : CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, amounts, &amount);
                }

                /* one rule for every budget: over is red, the last tenth is amber, the rest is plain */
                const float v = budgets[i].used / budgets[i].total;
                const cui_tone tone =
                    v > 1.0f ? CUI_TONE_DANGER : v >= 0.9f ? CUI_TONE_WARNING : CUI_TONE_NEUTRAL;
                ccui::ProgressOptions bar{};
                bar.height = 6.0f;
                bar.tone = tone;
                ccui::progress(ui, v > 1.0f ? 1.0f : v, &bar);
            }
        }
    }
}

void goals_card(ccui::ContextRef ui) {
    cui_card_opts card{};
    card.gap = 18.0f;
    card.width = CUI_GROW(1);
    card.min_width = 260.0f;
    {
        auto card_scope = ccui::card(ui, card);

        cui_box header{};
        header.width = CUI_FILL;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            cui_box titles{};
            titles.gap = 2.0f;
            titles.width = CUI_FILL;
            {
                auto titles_scope = ccui::column(ui, titles);

                ccui::label(ui, "Savings goals");

                ccui::TextOptions subtitle{};
                subtitle.size = 12.0f;
                subtitle.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "On track for 2 of 3", &subtitle);
            }

            ccui::ButtonOptions new_goal{};
            new_goal.size = CUI_SIZE_SM;
            new_goal.tooltip = "New goal";
            ccui::icon_button(ui, CUI_ICON_PLUS, &new_goal);
        }

        cui_box goals{};
        goals.width = CUI_FILL;
        goals.justify = CUI_JUSTIFY_BETWEEN;
        {
            auto goals_scope = ccui::row(ui, goals);

            static const char* names[] = {"Japan trip", "New laptop", "Emergency"};
            static const char* amounts[] = {"$3,240 of $4,000", "$1,100 of $2,400", "$9,800 of $10k"};
            static const float values[] = {0.81f, 0.46f, 0.98f};
            for (int i = 0; i < 3; ++i) {
                auto goal_id = ccui::id_scope(ui, i);

                cui_box goal{};
                goal.gap = 8.0f;
                goal.align = CUI_ALIGN_CENTER;
                {
                    auto goal_scope = ccui::column(ui, goal);

                    ccui::progress_ring(ui, "##goal", values[i], 72.0f);

                    ccui::TextOptions name{};
                    name.font = CUI_FONT_MEDIUM;
                    name.size = 13.0f;
                    ccui::text(ui, names[i], &name);

                    ccui::TextOptions amount{};
                    amount.size = 11.0f;
                    amount.color = CUI_COLOR_TEXT_MUTED;
                    ccui::text(ui, amounts[i], &amount);
                }
            }
        }
    }
}

void tone_icon(ccui::ContextRef ui, const char* icon, cui_tone tone) {
    static const cui_token tones[] = {CUI_TOKEN_TEXT_SECONDARY, CUI_TOKEN_INFO, CUI_TOKEN_SUCCESS,
                                      CUI_TOKEN_WARNING,        CUI_TOKEN_DANGER, CUI_TOKEN_SERIES_2,
                                      CUI_TOKEN_SERIES_3,       CUI_TOKEN_SERIES_4, CUI_TOKEN_ACCENT};
    const cui_color color = cui_token_color(ui.get(), tones[tone]);

    cui_box badge{};
    badge.width = CUI_PX(38);
    badge.height = CUI_PX(38);
    badge.radius = 12.0f;
    badge.bg = cui_alpha(color, 0.14f);
    badge.dir = CUI_STACK;
    badge.align = CUI_ALIGN_CENTER;
    badge.justify = CUI_JUSTIFY_CENTER;
    {
        auto badge_scope = ccui::box(ui, badge);
        ccui::icon(ui, icon, 16.0f, color);
    }
}

void transactions_card(ccui::ContextRef ui) {
    cui_card_opts card{};
    card.gap = 6.0f;
    card.width = CUI_GROW(2);
    {
        auto card_scope = ccui::card(ui, card);

        cui_box header{};
        header.width = CUI_FILL;
        header.pad_bottom = 8.0f;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            cui_box titles{};
            titles.gap = 2.0f;
            titles.width = CUI_FILL;
            {
                auto titles_scope = ccui::column(ui, titles);

                ccui::label(ui, "Recent transactions");

                ccui::TextOptions subtitle{};
                subtitle.size = 12.0f;
                subtitle.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, "Across all accounts", &subtitle);
            }

            ccui::ButtonOptions view_all{};
            view_all.variant = CUI_BUTTON_GHOST;
            view_all.size = CUI_SIZE_SM;
            view_all.icon_right = CUI_ICON_ARROW_RIGHT;
            ccui::button(ui, "View all", &view_all);
        }

        for (int i = 0; i < kTxnCount; ++i) {
            const Txn& t = txns[i];
            auto txn_id = ccui::id_scope(ui, i);

            cui_box line{};
            line.width = CUI_FILL;
            line.gap = 14.0f;
            line.pad_y = 7.0f;
            line.align = CUI_ALIGN_CENTER;
            {
                auto line_scope = ccui::row(ui, line);

                tone_icon(ui, t.icon, t.tone);

                cui_box detail{};
                detail.gap = 1.0f;
                detail.width = CUI_FILL;
                {
                    auto detail_scope = ccui::column(ui, detail);

                    ccui::TextOptions merchant{};
                    merchant.font = CUI_FONT_MEDIUM;
                    merchant.nowrap = true;
                    ccui::text(ui, t.merchant, &merchant);

                    ccui::TextOptions when{};
                    when.size = 12.0f;
                    when.color = CUI_COLOR_TEXT_MUTED;
                    when.nowrap = true;
                    ccui::text(ui, t.when, &when);
                }

                /* a phone keeps the merchant and the amount */
                if (ccui::viewport_size(ui).x >= 560.0f) ccui::badge(ui, t.category);

                char amount[32];
                std::snprintf(amount, sizeof amount, "%s$%.2f", t.amount < 0 ? "-" : "+",
                              static_cast<double>(t.amount < 0 ? -t.amount : t.amount));
                ccui::TextOptions value{};
                value.font = CUI_FONT_MEDIUM;
                value.tabular = true;
                value.width = CUI_PX(110);
                value.align = CUI_TEXT_RIGHT;
                value.color = t.amount > 0 ? CUI_COLOR_SUCCESS : CUI_COLOR_FOREGROUND;
                ccui::text(ui, amount, &value);
            }
        }
    }
}

void frame(ccui::ContextRef ui, AppState& s) {
    if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_K)) s.palette = true;

    cui_box page{};
    page.width = CUI_FILL;
    page.height = CUI_FILL;
    page.bg = CUI_COLOR_BACKGROUND;
    {
        auto page_scope = ccui::column(ui, page);

        topbar(ui, s);
        ccui::separator(ui);

        const bool narrow = compact(ui);
        cui_scroll_opts main_scroll{};
        main_scroll.id = "main";
        main_scroll.pad = narrow ? 16.0f : 32.0f;
        main_scroll.gap = narrow ? 16.0f : 20.0f;
        main_scroll.fade_edges = true;
        {
            auto main_scope = ccui::scroll(ui, main_scroll);

            cui_box title_row{};
            title_row.width = CUI_FILL;
            title_row.align = CUI_ALIGN_END;
            title_row.wrap = true;
            title_row.gap = 12.0f;
            {
                auto title_scope = ccui::row(ui, title_row);

                cui_box titles{};
                titles.gap = 4.0f;
                titles.width = CUI_FILL;
                titles.min_width = 240.0f;
                {
                    auto titles_scope = ccui::column(ui, titles);

                    ccui::TextOptions heading{};
                    heading.font = CUI_FONT_DISPLAY;
                    heading.size = 28.0f;
                    ccui::text(ui, "Overview", &heading);

                    ccui::secondary(ui, "Four accounts, synced at 6:42 pm");
                }

                cui_box actions{};
                actions.gap = 8.0f;
                {
                    auto actions_scope = ccui::row(ui, actions);

                    ccui::ButtonOptions statements{};
                    statements.icon = CUI_ICON_FILE_TEXT;
                    statements.variant = CUI_BUTTON_OUTLINE;
                    ccui::button(ui, "Statements", &statements);

                    ccui::ButtonOptions move{};
                    move.icon = CUI_ICON_SEND;
                    move.variant = CUI_BUTTON_PRIMARY;
                    ccui::button(ui, "Move money", &move);
                }
            }

            const float row_gap = narrow ? 16.0f : 20.0f;

            cui_box first_row{};
            first_row.width = CUI_FILL;
            first_row.gap = row_gap;
            first_row.align = CUI_ALIGN_STRETCH;
            first_row.wrap = true;
            {
                auto first_scope = ccui::row(ui, first_row);
                balance_card(ui, s);
                card_panel(ui, s);
            }

            cui_box second_row{};
            second_row.width = CUI_FILL;
            second_row.gap = row_gap;
            second_row.align = CUI_ALIGN_STRETCH;
            second_row.wrap = true;
            {
                auto second_scope = ccui::row(ui, second_row);
                spending_card(ui);
                budgets_card(ui);
                goals_card(ui);
            }

            cui_box third_row{};
            third_row.width = CUI_FILL;
            third_row.gap = 20.0f;
            third_row.align = CUI_ALIGN_STRETCH;
            {
                auto third_scope = ccui::row(ui, third_row);
                transactions_card(ui);
            }
        }
    }

    static const ccui::Command commands[] = {
        {"Send money", CUI_ICON_SEND, "Actions", nullptr},
        {"Freeze card", CUI_ICON_LOCK, "Actions", nullptr},
        {"Download statement", CUI_ICON_DOWNLOAD, "Actions", nullptr},
    };
    const int chosen = ccui::command_palette(ui, s.palette, commands, 3);
    if (chosen == 1) {
        s.frozen = !s.frozen;
    } else if (chosen >= 0) {
        ccui::ToastOptions toast{};
        toast.tone = CUI_TONE_SUCCESS;
        ccui::toast(ui, commands[chosen].title, &toast);
    }
}

}  // namespace

int main() {
    AppState state;
    state.range = 2;

    cui_app_desc desc{};
    desc.title = "Halden";
    desc.width = 1440;
    desc.height = 940;
    desc.theme = CUI_THEME_DARK;
    desc.accent = CUI_ACCENT_GREEN;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
