/* The CCUI port of CUI/examples/assistant.c: an AI chat app with a sidebar, a
 * conversation with reasoning, tool calls, a plan and sources, a composer and
 * a workspace panel. Sending a message plays a short scripted answer. Dark by
 * default. The workspace panel closes below 1180 points and the chat list
 * becomes a drawer below 760. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdio>

namespace {

struct AppState {
    int chat = 0;
    char draft[2048] = {};
    char asked[2048] = {};
    int model = 0;
    int vote = 0;
    double started = -1;      /* when the current answer began, < 0 idle */
    bool asked_once = false;
    const char* files[4] = {};
    int file_count = 0;
    int removed = -1;
    bool narrow = false;      /* a phone-sized window */
    bool drawer = false;      /* the chat list on a narrow window */
};

const cui_model models[] = {
    {"Atlas", "Longer answers, reads files and code", "New", CUI_ICON_LAYERS},
    {"Atlas Fast", "Short answers in about a second", nullptr, CUI_ICON_ZAP},
    {"Atlas Mini", "Runs on your own machine", nullptr, CUI_ICON_BOX},
};

const cui_source sources[] = {
    {"Immediate mode GUIs and why they keep coming back", "https://fieldnotes.dev/immediate-mode",
     "Retained and immediate mode toolkits and the trade offs between them."},
    {"Notes on subpixel text positioning", "https://glyphlab.io/notes/subpixel",
     "Shaping, hinting and subpixel positioning explained with examples."},
    {"Spring physics for interface motion", "https://motionbook.dev/springs",
     "Why spring physics feel more natural than cubic beziers for interface motion."},
};

const char* const answer =
    "Mostly because they do very little per frame. The interface is rebuilt from your data each frame, laid out "
    "in one pass and drawn in a handful of batches, so there is no tree of widget objects to keep in sync.\n\n"
    "Text is the expensive part, which is why glyphs are rasterized once into an atlas and reused. And motion "
    "feels quick when it is driven by springs that respond to input at once, instead of fixed length curves.";

void sidebar(ccui::ContextRef ui, AppState& s, bool drawer) {
    cui_box side{};
    side.width = drawer ? CUI_FILL : CUI_PX(264);
    side.height = CUI_FILL;
    side.bg = drawer ? CUI_TRANSPARENT : CUI_COLOR_SURFACE_MUTED;
    side.pad = drawer ? 0.0f : 12.0f;
    side.gap = 2.0f;
    {
        auto side_scope = ccui::column(ui, side);

        cui_box brand{};
        brand.gap = 10.0f;
        brand.pad_x = 6.0f;
        brand.pad_top = 4.0f;
        brand.pad_bottom = 10.0f;
        brand.align = CUI_ALIGN_CENTER;
        {
            auto brand_scope = ccui::row(ui, brand);

            cui_box logo{};
            logo.width = CUI_PX(28);
            logo.height = CUI_PX(28);
            logo.radius = 9.0f;
            logo.bg = CUI_COLOR_ACCENT;
            logo.dir = CUI_STACK;
            logo.align = CUI_ALIGN_CENTER;
            logo.justify = CUI_JUSTIFY_CENTER;
            {
                auto logo_scope = ccui::box(ui, logo);
                ccui::TextOptions letter{};
                letter.font = CUI_FONT_DISPLAY;
                letter.size = 16.0f;
                letter.color = CUI_COLOR_ACCENT_FOREGROUND;
                letter.line_height = 1.0f;
                ccui::text(ui, "M", &letter);
            }

            ccui::TextOptions title{};
            title.font = CUI_FONT_MEDIUM;
            title.size = 15.0f;
            title.width = CUI_FILL;
            title.nowrap = true;
            ccui::text(ui, "Muse", &title);

            ccui::ButtonOptions new_chat{};
            new_chat.size = CUI_SIZE_SM;
            new_chat.tooltip = "New chat";
            if (ccui::icon_button(ui, CUI_ICON_SQUARE_PEN, &new_chat)) {
                s.asked_once = false;
                s.started = -1;
                s.draft[0] = 0;
            }
        }

        ccui::nav_section(ui, "Today");
        static const char* today[] = {"Why immediate mode feels fast", "Quarterly report summary",
                                      "Spring presets for menus"};
        for (int i = 0; i < 3; ++i) {
            ccui::NavOptions item{};
            item.icon = CUI_ICON_MESSAGE_SQUARE;
            item.selected = s.chat == i;
            item.group = "chats";
            if (ccui::nav_item(ui, today[i], &item)) {
                s.chat = i;
                s.drawer = false;
            }
        }
        cui_box gap_today{};
        gap_today.height = CUI_PX(10);
        {
            auto gap_today_scope = ccui::box(ui, gap_today);
        }

        ccui::nav_section(ui, "Previous 7 days");
        static const char* week[] = {"Gantt chart layout ideas", "Kanban drag and drop",
                                     "Color palette for charts", "Release notes draft"};
        for (int i = 0; i < 4; ++i) {
            ccui::NavOptions item{};
            item.icon = CUI_ICON_MESSAGE_SQUARE;
            item.selected = s.chat == 3 + i;
            item.group = "chats";
            if (ccui::nav_item(ui, week[i], &item)) {
                s.chat = 3 + i;
                s.drawer = false;
            }
        }

        ccui::spacer(ui);

        cui_card_opts usage_card{};
        usage_card.pad = 14.0f;
        usage_card.gap = 8.0f;
        {
            auto usage_scope = ccui::card(ui, usage_card);

            cui_box usage_row{};
            usage_row.gap = 8.0f;
            usage_row.align = CUI_ALIGN_CENTER;
            {
                auto usage_row_scope = ccui::row(ui, usage_row);
                ccui::icon(ui, CUI_ICON_ZAP, 14.0f, CUI_COLOR_ACCENT);
                ccui::TextOptions usage_title{};
                usage_title.font = CUI_FONT_MEDIUM;
                usage_title.size = 13.0f;
                usage_title.width = CUI_FILL;
                ccui::text(ui, "Usage this month", &usage_title);
            }

            ccui::ProgressOptions usage_bar{};
            usage_bar.height = 6.0f;
            ccui::progress(ui, 0.42f, &usage_bar);

            ccui::TextOptions usage_text{};
            usage_text.size = 12.0f;
            usage_text.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui, "4,210 of 10,000 messages", &usage_text);
        }

        cui_box gap_usage{};
        gap_usage.height = CUI_PX(6);
        {
            auto gap_usage_scope = ccui::box(ui, gap_usage);
        }

        ccui::UserMenuOptions user{};
        user.detail = "mara@muse.dev";
        user.status = "online";
        auto user_scope = ccui::user_menu(ui, "Mara Quinn", user);
        if (user_scope) {
            ccui::MenuItemOptions settings_item{};
            settings_item.icon = CUI_ICON_SETTINGS;
            ccui::menu_item(ui, "Settings", &settings_item);

            ccui::MenuItemOptions shortcuts_item{};
            shortcuts_item.icon = CUI_ICON_KEYBOARD;
            ccui::menu_item(ui, "Keyboard shortcuts", &shortcuts_item);

            ccui::menu_separator(ui);

            ccui::MenuItemOptions logout_item{};
            logout_item.icon = CUI_ICON_LOG_OUT;
            ccui::menu_item(ui, "Log out", &logout_item);
        }
    }
}

void answer_block(ccui::ContextRef ui, AppState& s, const char* key, float t, bool live) {
    auto key_scope = ccui::id_scope(ui, key);
    const bool thinking = live && t < 2.6f;

    ccui::ReasoningOptions thoughts{};
    thoughts.thinking = thinking;
    thoughts.seconds = live ? (thinking ? t : 2.6f) : 6.0f;
    {
        auto reasoning_scope = ccui::reasoning(ui, "think", thoughts);
        if (reasoning_scope) {
            ccui::TextOptions thought_first{};
            thought_first.size = 13.5f;
            thought_first.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui,
                       "This is about perceived speed. Two parts: how little work a frame does, and how fast input "
                       "reaches the screen.",
                       &thought_first);

            ccui::TextOptions thought_second{};
            thought_second.size = 13.5f;
            thought_second.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui,
                       "Find sources on retained against immediate mode, text rendering cost and interface motion.",
                       &thought_second);
        }
    }

    if (!live || t > 1.2f) {
        const ccui::TaskStatus st = live && t < 3.6f ? CUI_TASK_RUNNING : CUI_TASK_DONE;
        ccui::ToolCallOptions call{};
        call.icon = CUI_ICON_GLOBE;
        call.detail = "immediate mode gui performance";
        call.status = st;
        call.seconds = st == CUI_TASK_DONE ? 1.4f : t - 1.2f;
        call.input = "{\"query\": \"immediate mode gui performance\", \"limit\": 5}";
        call.output = "{\"results\": 3, \"took_ms\": 1380}";
        ccui::tool_call(ui, "search", "web_search", &call);
    }

    if (live && t > 2.6f && t < 4.2f) {
        ccui::AgentStatusOptions reading{};
        reading.status = CUI_TASK_RUNNING;
        reading.seconds = t - 2.6f;
        ccui::agent_status(ui, "Reading 3 sources", &reading);
    }

    if (!live || t > 3.6f) {
        if (live) {
            ccui::TextFxOptions fx{};
            fx.size = 15.0f;
            fx.speed = 140.0f;
            fx.caret = true;
            ccui::typewriter(ui, "answer", answer, &fx);
        } else {
            ccui::TextOptions answer_text{};
            answer_text.size = 15.0f;
            ccui::text(ui, answer, &answer_text);
        }

        if (!live || t > 6.5f) {
            cui_box citation_row{};
            citation_row.gap = 6.0f;
            citation_row.align = CUI_ALIGN_CENTER;
            {
                auto citation_scope = ccui::row(ui, citation_row);
                for (int k = 0; k < 3; ++k) ccui::citation(ui, k + 1, sources[k]);
            }

            ccui::source_list(ui, "sources", sources, 3);

            ccui::ResponseActionsOptions actions{};
            actions.copy_text = answer;
            actions.vote = &s.vote;
            const int act = ccui::response_actions(ui, "actions", &actions);
            if (act & CUI_RESPONSE_REGENERATE) s.started = ccui::time(ui);
            if (act & CUI_RESPONSE_SHARE) {
                ccui::ToastOptions copied{};
                copied.tone = CUI_TONE_SUCCESS;
                ccui::toast(ui, "Link copied", &copied);
            }
        }
    }
}

void conversation(ccui::ContextRef ui, AppState& s) {
    const double now = ccui::time(ui);
    const float t = s.started >= 0 ? static_cast<float>(now - s.started) : 99.0f;

    cui_box page{};
    page.width = CUI_FILL;
    page.height = CUI_FILL;
    {
        auto page_scope = ccui::column(ui, page);

        cui_box header{};
        header.width = CUI_FILL;
        header.pad_x = s.narrow ? 12.0f : 20.0f;
        header.pad_y = 12.0f;
        header.gap = s.narrow ? 6.0f : 10.0f;
        header.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header);

            if (s.narrow) {
                ccui::ButtonOptions chats{};
                chats.tooltip = "Chats";
                if (ccui::icon_button(ui, CUI_ICON_MENU, &chats)) s.drawer = true;
            }

            ccui::ModelPickerOptions picker{};
            picker.ghost = true;
            picker.placement = CUI_PLACE_BOTTOM_START;
            ccui::model_picker(ui, "model", models, 3, s.model, &picker);

            ccui::spacer(ui);

            static const ccui::VizItem parts[] = {
                {"Instructions", 3200.0f},
                {"Files", 41800.0f},
                {"Messages", 68400.0f},
            };
            ccui::ContextMeterOptions ctx{};
            ctx.parts = parts;
            ctx.part_count = 3;
            ccui::context_meter(ui, "ctx", 113400.0f, 200000.0f, &ctx);

            if (s.narrow) {
                ccui::ButtonOptions share_icon{};
                share_icon.tooltip = "Share";
                ccui::icon_button(ui, CUI_ICON_SHARE_2, &share_icon);
            } else {
                ccui::ButtonOptions share_button{};
                share_button.icon = CUI_ICON_SHARE_2;
                share_button.variant = CUI_BUTTON_OUTLINE;
                share_button.size = CUI_SIZE_SM;
                ccui::button(ui, "Share", &share_button);
            }
        }

        ccui::separator(ui);

        ccui::ScrollOptions chat{};
        chat.id = "chat";
        chat.width = CUI_FILL;
        chat.height = CUI_FILL;
        chat.fade_edges = true;
        {
            auto chat_scope = ccui::scroll(ui, chat);

            cui_box centered{};
            centered.width = CUI_FILL;
            centered.justify = CUI_JUSTIFY_CENTER;
            centered.pad_x = s.narrow ? 12.0f : 24.0f;
            centered.pad_y = s.narrow ? 16.0f : 24.0f;
            {
                auto centered_scope = ccui::row(ui, centered);

                cui_box thread{};
                thread.width = CUI_FILL;
                thread.max_width = 760.0f;
                thread.gap = 14.0f;
                {
                    auto thread_scope = ccui::column(ui, thread);

                    ccui::ChatOptions question{};
                    question.mine = true;
                    ccui::chat_message(ui, "Why do immediate mode toolkits feel so fast? Cite a few sources.",
                                       &question);

                    answer_block(ui, s, "first", t, false);
                    if (s.asked_once) {
                        ccui::gap(ui, 12.0f);

                        ccui::ChatOptions follow_up{};
                        follow_up.mine = true;
                        ccui::chat_message(ui, s.asked, &follow_up);

                        answer_block(ui, s, "second", t, true);
                    }
                }
            }
        }

        cui_box composer_row{};
        composer_row.width = CUI_FILL;
        composer_row.justify = CUI_JUSTIFY_CENTER;
        composer_row.pad_x = s.narrow ? 12.0f : 24.0f;
        composer_row.pad_bottom = s.narrow ? 12.0f : 20.0f;
        {
            auto composer_row_scope = ccui::row(ui, composer_row);

            cui_box composer_column{};
            composer_column.width = CUI_FILL;
            composer_column.max_width = 760.0f;
            composer_column.gap = 8.0f;
            {
                auto composer_column_scope = ccui::column(ui, composer_column);

                const bool busy = s.asked_once && t < 7.5f;
                ccui::ComposerOptions composer{};
                composer.placeholder = "Ask a follow up";
                composer.busy = busy;
                composer.attachments = s.files;
                composer.attachment_count = s.file_count;
                composer.removed = &s.removed;
                composer.models = models;
                composer.model_count = 3;
                composer.model = &s.model;
                const int ev = ccui::chat_composer(ui, "composer", s.draft, sizeof s.draft, &composer);
                if (ev & CUI_COMPOSER_SEND) {
                    std::snprintf(s.asked, sizeof s.asked, "%s", s.draft);
                    s.draft[0] = 0;
                    s.asked_once = true;
                    s.started = ccui::time(ui);
                }
                if (ev & CUI_COMPOSER_STOP) s.started = ccui::time(ui) - 99;
                if ((ev & CUI_COMPOSER_REMOVE) && s.removed >= 0 && s.removed < s.file_count) {
                    for (int k = s.removed; k < s.file_count - 1; ++k) s.files[k] = s.files[k + 1];
                    --s.file_count;
                }
                if (ev & CUI_COMPOSER_ATTACH) ccui::toast(ui, "Drop files on the window to attach them");

                ccui::TextOptions note{};
                note.size = 12.0f;
                note.color = CUI_COLOR_TEXT_MUTED;
                note.align = CUI_TEXT_CENTER;
                note.width = CUI_FILL;
                ccui::text(ui, "Answers can be wrong. Each one links the sources it used.", &note);
            }
        }
    }
}

void side_panel(ccui::ContextRef ui, AppState& s) {
    const double now = ccui::time(ui);
    const float t = s.asked_once && s.started >= 0 ? static_cast<float>(now - s.started) : 99.0f;

    cui_box panel{};
    panel.width = CUI_PX(330);
    panel.height = CUI_FILL;
    panel.bg = CUI_COLOR_SURFACE;
    panel.pad = 20.0f;
    panel.gap = 16.0f;
    {
        auto panel_scope = ccui::column(ui, panel);

        ccui::TextOptions workspace_title{};
        workspace_title.font = CUI_FONT_MEDIUM;
        workspace_title.size = 15.0f;
        ccui::text(ui, "Workspace", &workspace_title);

        ccui::PlanStep steps[] = {
            {"Search for sources", "3 results", t > 3.6f ? CUI_TASK_DONE : CUI_TASK_RUNNING},
            {"Read the sources", t > 4.2f ? "3 of 3" : "Reading",
             t > 4.2f ? CUI_TASK_DONE : t > 2.6f ? CUI_TASK_RUNNING : CUI_TASK_PENDING},
            {"Write the answer", nullptr, t > 7.5f ? CUI_TASK_DONE : t > 3.6f ? CUI_TASK_RUNNING : CUI_TASK_PENDING},
            {"Check the citations", nullptr, t > 7.5f ? CUI_TASK_DONE : CUI_TASK_PENDING},
        };
        ccui::AgentPlanOptions plan{};
        plan.title = "Plan";
        ccui::agent_plan(ui, "plan", steps, 4, &plan);

        ccui::label(ui, "Files");

        cui_box file_list{};
        file_list.gap = 6.0f;
        file_list.width = CUI_FILL;
        {
            auto file_list_scope = ccui::column(ui, file_list);

            static const char* names[] = {"quarterly-report.pdf", "metrics.csv", "notes.md"};
            static const char* sizes[] = {"2.4 MB", "86 KB", "4 KB"};
            for (int k = 0; k < 3; ++k) {
                auto file_id = ccui::id_scope(ui, k);

                cui_box file_row{};
                file_row.gap = 10.0f;
                file_row.align = CUI_ALIGN_CENTER;
                file_row.width = CUI_FILL;
                file_row.pad = 8.0f;
                file_row.radius = 12.0f;
                file_row.bg = CUI_COLOR_SURFACE_MUTED;
                {
                    auto file_row_scope = ccui::row(ui, file_row);
                    ccui::icon(ui, CUI_ICON_FILE_TEXT, 16.0f, CUI_COLOR_TEXT_SECONDARY);

                    ccui::TextOptions name_text{};
                    name_text.size = 13.0f;
                    name_text.width = CUI_FILL;
                    name_text.nowrap = true;
                    ccui::text(ui, names[k], &name_text);

                    ccui::TextOptions size_text{};
                    size_text.size = 12.0f;
                    size_text.color = CUI_COLOR_TEXT_MUTED;
                    ccui::text(ui, sizes[k], &size_text);
                }
            }
        }

        ccui::label(ui, "Try asking");

        static const ccui::PromptSuggestion suggestions[] = {
            {CUI_ICON_CHART_BAR, "Compare with last quarter", "Revenue, churn and costs"},
            {CUI_ICON_LIST_CHECKS, "Turn this into a checklist", nullptr},
        };
        ccui::PromptSuggestionsOptions suggestion_options{};
        suggestion_options.columns = 1;
        const int pick = ccui::prompt_suggestions(ui, "sugg", suggestions, 2, &suggestion_options);
        if (pick >= 0) std::snprintf(s.draft, sizeof s.draft, "%s", suggestions[pick].title);
    }
}

void frame(ccui::ContextRef ui, AppState& s) {
    const float vw = ccui::viewport_size(ui).x;
    s.narrow = vw < 760.0f;
    if (!s.narrow) s.drawer = false;

    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    root.align = CUI_ALIGN_STRETCH;
    root.bg = CUI_COLOR_BACKGROUND;
    {
        auto root_scope = ccui::row(ui, root);
        if (!s.narrow) {
            sidebar(ui, s, false);
            ccui::separator(ui);
        }
        conversation(ui, s);
        if (vw >= 1180.0f) {
            ccui::separator(ui);
            side_panel(ui, s);
        }
    }

    ccui::SheetOptions sheet_options{};
    sheet_options.side = CUI_SIDE_LEFT;
    sheet_options.size = 300.0f;
    auto sheet_scope = ccui::sheet(ui, "Muse", s.drawer, sheet_options);
    if (sheet_scope) sidebar(ui, s, true);
}

}  // namespace

int main() {
    AppState state;
    state.started = -1;
    state.files[0] = "quarterly-report.pdf";
    state.files[1] = "metrics.csv";
    state.file_count = 2;
    state.removed = -1;
    std::snprintf(state.draft, sizeof state.draft, "Now compare these numbers with last quarter.");

    cui_app_desc desc{};
    desc.title = "Muse";
    desc.width = 1440;
    desc.height = 900;
    desc.theme = CUI_THEME_DARK;
    desc.accent = CUI_ACCENT_NEUTRAL;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
