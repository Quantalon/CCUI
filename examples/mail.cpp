/* Mail: a three pane inbox with folders, search, a reading pane and a
 * compose dialog. Narrower windows drop to two panes with the folders in a
 * drawer, and a phone shows one pane at a time.
 *
 * The CCUI port of CUI/examples/mail.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cctype>
#include <cstdio>
#include <cstring>

namespace {

struct Message {
    const char* from;
    const char* email;
    const char* subject;
    const char* preview;
    const char* time;
    const char* body;
    int folder;             /* 0 inbox, 1 starred, 2 sent, 3 archive */
    bool unread;
    bool starred;
    int label;              /* -1 none, else tone */
};

Message messages[] = {
    {"Jonas Berg", "jonas@northlight.io", "Review of the onboarding flow",
     "I went through all six screens on a 13 inch laptop. Step three scrolls before the button is visible.",
     "9:41",
     "Hi Maya,\n\nI went through all six screens on a 13 inch laptop. Step three scrolls before the button is visible, and the skip link reads like an error.\n\nCould we look at it together on Thursday at 10?\n\nJonas",
     0, true, true, CUI_TONE_INFO},
    {"Priya Nair", "priya@harbor.dev", "Invoice 2024-118",
     "The October invoice is attached. Payment terms are 30 days as usual.", "8:15",
     "Hi,\n\nThe October invoice is attached. Payment terms are 30 days as usual. Let me know if the purchase order number needs to change.\n\nPriya",
     0, true, false, -1},
    {"Tomas Rivera", "tomas@kiln.app", "Export is slow for large projects",
     "A 900 file project takes about four minutes to export on my machine.", "Yesterday",
     "A 900 file project takes about four minutes to export on my machine, most of it in the thumbnail step. I attached a trace.\n\nTomas",
     0, false, true, CUI_TONE_WARNING},
    {"Lena Fischer", "lena@fischer.dev", "Re: Release notes draft",
     "Looks good. I tightened the second paragraph and fixed two links.", "Yesterday",
     "Looks good. I tightened the second paragraph and fixed two links that pointed at the old docs.\n\nLena",
     0, false, false, CUI_TONE_SUCCESS},
    {"Aiko Tanaka", "aiko@tanaka.design", "Icons for the settings page",
     "Here are the twelve icons at 16 and 20 px, outline only.", "Mon",
     "Here are the twelve icons at 16 and 20 px, outline only, on the same 1.5 px stroke as the rest of the set.\n\nAiko",
     0, false, false, CUI_TONE_VIOLET},
    {"Sam Whitfield", "sam@whitfield.co", "Office closed on Friday",
     "The building is closed for maintenance. Work from home if you can.", "Mon",
     "The building is closed for maintenance on Friday. Work from home if you can; the server room stays reachable over the VPN.\n\nSam",
     3, false, true, -1},
};

constexpr int kMessageCount = static_cast<int>(sizeof messages / sizeof messages[0]);

struct MailApp {
    int folder = 0;
    int selected = 0;
    char query[64] = {};
    float split1 = 0.2f;
    float split2 = 0.38f;
    bool compose = false;
    char to[96] = {};
    char subject[128] = {};
    char body[1024] = {};
    bool dark = false;
    int panes = 0;          /* 3, 2 or 1, from the window width */
    bool reading = false;   /* one pane: the message is open */
    bool drawer = false;    /* folders in a drawer below three panes */
};

bool match(const Message* m, const char* q) {
    if (!q[0]) return true;
    char hay[1024];
    char needle[64];
    std::snprintf(hay, sizeof hay, "%s %s %s", m->from, m->subject, m->preview);
    std::snprintf(needle, sizeof needle, "%s", q);
    for (char* p = hay; *p; ++p) {
        *p = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
    }
    for (char* p = needle; *p; ++p) {
        *p = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
    }
    return std::strstr(hay, needle) != nullptr;
}

bool in_folder(const Message* m, int folder) {
    if (folder == 1) return m->starred;
    return m->folder == folder;
}

void folders(ccui::ContextRef ui, MailApp* a, bool drawer) {
    static const char* names[] = {"Inbox", "Starred", "Sent", "Archive"};
    static const char* icons[] = {CUI_ICON_INBOX, CUI_ICON_STAR, CUI_ICON_SEND, CUI_ICON_ARCHIVE};

    cui_box folder_column{};
    folder_column.width = CUI_FILL;
    folder_column.height = CUI_FILL;
    folder_column.bg = drawer ? CUI_TRANSPARENT : CUI_COLOR_SURFACE_MUTED;
    folder_column.pad = drawer ? 0.0f : 12.0f;
    folder_column.gap = 2.0f;
    {
        auto folder_scope = ccui::column(ui, folder_column);

        cui_box profile_row{};
        profile_row.pad_x = 6.0f;
        profile_row.pad_bottom = 12.0f;
        profile_row.gap = 10.0f;
        {
            auto profile_scope = ccui::row(ui, profile_row);

            ccui::AvatarOptions avatar{};
            avatar.size = 28.0f;
            ccui::avatar(ui, "Maya Okafor", &avatar);

            cui_box profile_text{};
            profile_text.gap = 0.0f;
            profile_text.width = CUI_FILL;
            {
                auto profile_text_scope = ccui::column(ui, profile_text);

                ccui::TextOptions name{};
                name.font = CUI_FONT_MEDIUM;
                name.nowrap = true;
                ccui::text(ui, "Maya Okafor", &name);

                ccui::TextOptions email{};
                email.size = 12.0f;
                email.color = CUI_COLOR_TEXT_SECONDARY;
                email.nowrap = true;
                ccui::text(ui, "maya@fieldwork.studio", &email);
            }
        }

        ccui::ButtonOptions compose{};
        compose.variant = CUI_BUTTON_PRIMARY;
        compose.icon = CUI_ICON_SQUARE_PEN;
        compose.full_width = true;
        if (ccui::button(ui, "Compose", &compose)) {
            a->compose = true;
            a->drawer = false;
        }

        ccui::gap(ui, 10.0f);

        for (int f = 0; f < 4; ++f) {
            int unread = 0;
            for (int i = 0; i < kMessageCount; ++i) {
                if (in_folder(&messages[i], f) && messages[i].unread) ++unread;
            }
            char badge[8];
            std::snprintf(badge, sizeof badge, "%d", unread);
            ccui::NavOptions item{};
            item.icon = icons[f];
            item.selected = a->folder == f;
            item.badge = unread ? badge : nullptr;
            if (ccui::nav_item(ui, names[f], &item)) {
                a->folder = f;
                a->selected = -1;
                a->drawer = false;
                a->reading = false;
            }
        }

        ccui::spacer(ui);
        ccui::nav_section(ui, "Labels");

        static const char* labels[] = {"Work", "Personal", "Urgent"};
        static const int tones[] = {CUI_TONE_INFO, CUI_TONE_VIOLET, CUI_TONE_WARNING};
        for (int l = 0; l < 3; ++l) {
            cui_box label_row{};
            label_row.gap = 10.0f;
            label_row.pad_x = 10.0f;
            label_row.pad_y = 6.0f;
            {
                auto label_scope = ccui::row(ui, label_row);

                ccui::BadgeOptions badge_opts{};
                badge_opts.tone = static_cast<cui_tone>(tones[l]);
                ccui::badge(ui, labels[l], &badge_opts);
            }
        }
    }
}

/* List rows: a quiet fill when selected or hovered, a hairline between the others. */
struct RowBackground {
    bool hovered;
    bool selected;
    bool last;
};

void paint_row(cui_ctx* ui, cui_rect r, void* user) {
    RowBackground* b = static_cast<RowBackground*>(user);
    if (b->selected) {
        cui_draw_rect(ui, r, CUI_CORNERS(10.0f), cui_token_color(ui, CUI_TOKEN_ACTIVE));
    } else if (b->hovered) {
        cui_draw_rect(ui, r, CUI_CORNERS(10.0f), cui_token_color(ui, CUI_TOKEN_HOVER));
    } else if (!b->last) {
        cui_rect line{};
        line.x = r.x + 26.0f;
        line.y = r.y + r.h - 1.0f;
        line.w = r.w - 38.0f;
        line.h = 1.0f;
        cui_draw_rect(ui, line, CUI_CORNERS(0.0f), cui_token_color(ui, CUI_TOKEN_BORDER_SUBTLE));
    }
}

void message_list(ccui::ContextRef ui, MailApp* a) {
    static const char* names[] = {"Inbox", "Starred", "Sent", "Archive"};

    cui_box list_column{};
    list_column.width = CUI_FILL;
    list_column.height = CUI_FILL;
    list_column.gap = 10.0f;
    list_column.pad = 12.0f;
    {
        auto list_scope = ccui::column(ui, list_column);

        cui_box header_row{};
        header_row.pad_x = 4.0f;
        header_row.pad_top = 4.0f;
        header_row.gap = 6.0f;
        header_row.width = CUI_FILL;
        {
            auto header_scope = ccui::row(ui, header_row);

            if (a->panes < 3) {
                ccui::ButtonOptions folders_button{};
                folders_button.tooltip = "Folders";
                if (ccui::icon_button(ui, CUI_ICON_MENU, &folders_button)) a->drawer = true;
            }

            cui_box title_box{};
            title_box.width = CUI_FILL;
            {
                auto title_scope = ccui::box(ui, title_box);
                ccui::heading(ui, names[a->folder], 4);
            }

            if (a->panes < 3) {
                ccui::ButtonOptions compose_button{};
                compose_button.tooltip = "Compose";
                if (ccui::icon_button(ui, CUI_ICON_SQUARE_PEN, &compose_button)) a->compose = true;
            }
        }

        ccui::InputOptions search_opts{};
        search_opts.placeholder = "Search mail";
        search_opts.size = CUI_SIZE_SM;
        ccui::search(ui, "search", a->query, sizeof a->query, &search_opts);

        cui_scroll_opts list_opts{};
        list_opts.id = "list";
        list_opts.gap = 0.0f;
        list_opts.fade_edges = true;
        {
            auto scroll_scope = ccui::scroll(ui, list_opts);

            int shown = 0;
            for (int i = 0; i < kMessageCount; ++i) {
                Message* m = &messages[i];
                if (!in_folder(m, a->folder) || !match(m, a->query)) continue;
                ++shown;
                auto row_scope = ccui::id_scope(ui, i);
                int next = i + 1;
                while (next < kMessageCount &&
                       (!in_folder(&messages[next], a->folder) || !match(&messages[next], a->query))) {
                    ++next;
                }
                cui_box row_box{};
                row_box.dir = CUI_STACK;
                row_box.width = CUI_FILL;
                {
                    auto row_box_scope = ccui::box(ui, row_box);

                    bool& hover = ccui::state<bool>(ui, ccui::make_id(ui, "bg"));
                    RowBackground b{hover, a->selected == i,
                                    next >= kMessageCount || a->selected == next};
                    cui_canvas_result res =
                        cui_canvas(ui.get(), "bg", CUI_FILL, CUI_FILL, paint_row, &b, sizeof b);
                    hover = res.hovered;
                    if (res.clicked) {
                        a->selected = i;
                        m->unread = false;
                        a->reading = true;
                    }

                    /* Every row keeps the dot's gutter, so names line up read or unread. */
                    cui_box mail_row{};
                    mail_row.width = CUI_FILL;
                    mail_row.pad_y = 12.0f;
                    mail_row.pad_right = 12.0f;
                    mail_row.align = CUI_ALIGN_START;
                    {
                        auto mail_row_scope = ccui::row(ui, mail_row);

                        cui_box gutter{};
                        gutter.width = CUI_PX(26);
                        gutter.pad_top = 6.0f;
                        gutter.align = CUI_ALIGN_CENTER;
                        {
                            auto gutter_scope = ccui::box(ui, gutter);
                            if (m->unread) {
                                cui_box dot{};
                                dot.width = CUI_PX(7);
                                dot.height = CUI_PX(7);
                                dot.radius = 4.0f;
                                dot.bg = CUI_COLOR_ACCENT;
                                auto dot_scope = ccui::box(ui, dot);
                            }
                        }

                        cui_box message_text{};
                        message_text.gap = 3.0f;
                        message_text.width = CUI_FILL;
                        {
                            auto message_text_scope = ccui::column(ui, message_text);

                            cui_box sender_row{};
                            sender_row.gap = 8.0f;
                            sender_row.width = CUI_FILL;
                            {
                                auto sender_scope = ccui::row(ui, sender_row);

                                ccui::TextOptions from{};
                                from.font = m->unread ? CUI_FONT_MEDIUM : CUI_FONT_BODY;
                                from.nowrap = true;
                                from.width = CUI_FILL;
                                ccui::text(ui, m->from, &from);

                                ccui::TextOptions time{};
                                time.size = 12.0f;
                                time.color = CUI_COLOR_TEXT_MUTED;
                                time.nowrap = true;
                                ccui::text(ui, m->time, &time);
                            }

                            ccui::TextOptions subject{};
                            subject.font = CUI_FONT_MEDIUM;
                            subject.size = 12.5f;
                            subject.nowrap = true;
                            ccui::text(ui, m->subject, &subject);

                            ccui::TextOptions preview{};
                            preview.size = 12.0f;
                            preview.color = CUI_COLOR_TEXT_SECONDARY;
                            preview.nowrap = true;
                            ccui::text(ui, m->preview, &preview);
                        }
                    }
                }

                auto row_menu = ccui::context_menu(ui, "row-menu");
                if (row_menu) {
                    ccui::MenuItemOptions read{};
                    read.icon = CUI_ICON_MAIL;
                    if (ccui::menu_item(ui, m->unread ? "Mark as read" : "Mark as unread", &read)) {
                        m->unread = !m->unread;
                    }

                    ccui::MenuItemOptions star{};
                    star.icon = CUI_ICON_STAR;
                    if (ccui::menu_item(ui, m->starred ? "Unstar" : "Star", &star)) {
                        m->starred = !m->starred;
                    }

                    ccui::MenuItemOptions archive{};
                    archive.icon = CUI_ICON_ARCHIVE;
                    if (ccui::menu_item(ui, "Archive", &archive)) m->folder = 3;
                }
            }

            if (!shown) {
                ccui::EmptyOptions empty{};
                empty.icon = CUI_ICON_INBOX;
                empty.description = "You are all caught up.";
                ccui::empty_state(ui, "No messages", &empty);
            }
        }
    }
}

void reading_pane(ccui::ContextRef ui, MailApp* a) {
    cui_box pane{};
    pane.width = CUI_FILL;
    pane.height = CUI_FILL;
    {
        auto pane_scope = ccui::column(ui, pane);

        if (a->selected < 0) {
            cui_box empty_column{};
            empty_column.width = CUI_FILL;
            empty_column.height = CUI_FILL;
            empty_column.justify = CUI_JUSTIFY_CENTER;
            {
                auto empty_scope = ccui::column(ui, empty_column);

                ccui::EmptyOptions empty{};
                empty.icon = CUI_ICON_MAIL;
                empty.description = "Choose a message to read it here.";
                ccui::empty_state(ui, "No message selected", &empty);
            }
        } else {
            Message* m = &messages[a->selected];

            cui_box message_header{};
            message_header.gap = 4.0f;
            message_header.pad_x = a->panes == 1 ? 12.0f : 20.0f;
            message_header.pad_y = 10.0f;
            {
                auto header_scope = ccui::row(ui, message_header);

                if (a->panes == 1) {
                    ccui::ButtonOptions back{};
                    back.tooltip = "Back to the list";
                    if (ccui::icon_button(ui, CUI_ICON_CHEVRON_LEFT, &back)) a->reading = false;
                }

                ccui::ButtonOptions archive_button{};
                archive_button.tooltip = "Archive";
                archive_button.shortcut = "E";
                if (ccui::icon_button(ui, CUI_ICON_ARCHIVE, &archive_button)) {
                    m->folder = 3;
                    a->selected = -1;
                    ccui::ToastOptions toast{};
                    toast.action = "Undo";
                    ccui::toast(ui, "Archived", &toast);
                }

                ccui::ButtonOptions delete_button{};
                delete_button.tooltip = "Delete";
                ccui::icon_button(ui, CUI_ICON_TRASH_2, &delete_button);

                ccui::ButtonOptions star_button{};
                star_button.tooltip = m->starred ? "Unstar" : "Star";
                star_button.selected = m->starred;
                star_button.color = m->starred ? CUI_COLOR_WARNING : CUI_TRANSPARENT;
                if (ccui::icon_button(ui, CUI_ICON_STAR, &star_button)) m->starred = !m->starred;

                ccui::spacer(ui);

                ccui::ButtonOptions reply{};
                reply.icon = CUI_ICON_UNDO_2;
                reply.size = CUI_SIZE_SM;
                if (ccui::button(ui, "Reply", &reply)) {
                    a->compose = true;
                    std::snprintf(a->to, sizeof a->to, "%s", m->email);
                    std::snprintf(a->subject, sizeof a->subject, "Re: %s", m->subject);
                }
            }

            ccui::separator(ui);

            /* The archive button clears selected; do not draw the old message this frame. */
            if (a->selected >= 0) {
                cui_scroll_opts reader{};
                reader.id = "reader";
                reader.pad = a->panes == 1 ? 16.0f : 28.0f;
                reader.gap = 18.0f;
                reader.fade_edges = true;
                {
                    auto reader_scope = ccui::scroll(ui, reader);

                    ccui::heading(ui, m->subject, 3);

                    cui_box sender_row{};
                    sender_row.gap = 12.0f;
                    {
                        auto sender_scope = ccui::row(ui, sender_row);

                        ccui::AvatarOptions avatar{};
                        avatar.size = 36.0f;
                        ccui::avatar(ui, m->from, &avatar);

                        cui_box sender_text{};
                        sender_text.gap = 1.0f;
                        sender_text.width = CUI_FILL;
                        {
                            auto sender_text_scope = ccui::column(ui, sender_text);

                            ccui::TextOptions from{};
                            from.font = CUI_FONT_MEDIUM;
                            from.nowrap = true;
                            ccui::text(ui, m->from, &from);

                            ccui::TextOptions email{};
                            email.size = 12.0f;
                            email.color = CUI_COLOR_TEXT_SECONDARY;
                            email.nowrap = true;
                            ccui::text(ui, m->email, &email);
                        }

                        if (m->label >= 0) {
                            const char* label =
                                m->label == CUI_TONE_INFO     ? "Work"
                                : m->label == CUI_TONE_VIOLET ? "Personal"
                                : m->label == CUI_TONE_WARNING ? "Urgent"
                                                               : "Merged";
                            ccui::BadgeOptions badge{};
                            badge.tone = static_cast<cui_tone>(m->label);
                            ccui::badge(ui, label, &badge);
                        }

                        ccui::TextOptions time{};
                        time.size = 12.0f;
                        time.color = CUI_COLOR_TEXT_MUTED;
                        time.nowrap = true;
                        ccui::text(ui, m->time, &time);
                    }

                    ccui::TextOptions body{};
                    body.line_height = 1.6f;
                    ccui::text(ui, m->body, &body);
                }
            }
        }
    }
}

void frame(ccui::ContextRef ui, MailApp& a) {
    if (!ccui::wants_keyboard(ui) && ccui::key_pressed(ui, CUI_KEY_C)) a.compose = true;
    const float vw = ccui::viewport_size(ui).x;
    a.panes = vw < 720.0f ? 1 : vw < 1100.0f ? 2 : 3;
    if (a.panes == 3) a.drawer = false;

    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    root.bg = CUI_COLOR_BACKGROUND;
    {
        auto root_scope = ccui::box(ui, root);

        if (a.panes == 3) {
            cui_split_opts outer{};
            outer.min_first = 200.0f;
            outer.min_second = 600.0f;
            {
                auto outer_scope = ccui::split(ui, "outer", a.split1, outer);

                folders(ui, &a, false);
                ccui::split_next(ui);

                cui_split_opts inner{};
                inner.min_first = 280.0f;
                inner.min_second = 320.0f;
                {
                    auto inner_scope = ccui::split(ui, "inner", a.split2, inner);

                    message_list(ui, &a);
                    ccui::split_next(ui);
                    reading_pane(ui, &a);
                }
            }
        } else if (a.panes == 2) {
            cui_split_opts inner{};
            inner.min_first = 260.0f;
            inner.min_second = 320.0f;
            {
                auto inner_scope = ccui::split(ui, "inner", a.split2, inner);

                message_list(ui, &a);
                ccui::split_next(ui);
                reading_pane(ui, &a);
            }
        } else if (a.reading && a.selected >= 0) {
            reading_pane(ui, &a);
        } else {
            message_list(ui, &a);
        }
    }

    {
        cui_sheet_opts sheet{};
        sheet.side = CUI_SIDE_LEFT;
        sheet.size = 280.0f;
        auto sheet_scope = ccui::sheet(ui, "Mail", a.drawer, sheet);
        if (sheet_scope) folders(ui, &a, true);
    }

    {
        cui_dialog_opts dialog{};
        dialog.width = 560.0f;
        auto dialog_scope = ccui::dialog(ui, "New message", a.compose, dialog);
        if (dialog_scope) {
            ccui::InputOptions to{};
            to.label = "To";
            to.icon = CUI_ICON_AT_SIGN;
            to.autofocus = true;
            ccui::input(ui, "to", a.to, sizeof a.to, &to);

            ccui::InputOptions subject{};
            subject.label = "Subject";
            ccui::input(ui, "subject", a.subject, sizeof a.subject, &subject);

            ccui::InputOptions body{};
            body.height = 180.0f;
            body.placeholder = "Write your message";
            ccui::textarea(ui, "body", a.body, sizeof a.body, &body);

            {
                auto footer = ccui::dialog_footer(ui);

                ccui::ButtonOptions discard{};
                discard.variant = CUI_BUTTON_GHOST;
                if (ccui::button(ui, "Discard", &discard)) {
                    a.compose = false;
                    a.to[0] = a.subject[0] = a.body[0] = 0;
                }

                ccui::ButtonOptions send{};
                send.variant = CUI_BUTTON_PRIMARY;
                send.icon = CUI_ICON_SEND;
                send.disabled = !a.to[0];
                if (ccui::button(ui, "Send", &send)) {
                    a.compose = false;
                    ccui::ToastOptions toast{};
                    toast.description = a.subject[0] ? a.subject : "No subject";
                    toast.tone = CUI_TONE_SUCCESS;
                    ccui::toast(ui, "Message sent", &toast);
                    a.to[0] = a.subject[0] = a.body[0] = 0;
                }
            }
        }
    }
}

}  // namespace

int main() {
    MailApp state;
    state.folder = 0;
    state.selected = 0;
    state.split1 = 0.2f;
    state.split2 = 0.38f;
    messages[0].unread = false;

    cui_app_desc desc{};
    desc.title = "Mail";
    desc.width = 1280;
    desc.height = 800;
    desc.accent = CUI_ACCENT_BLUE;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
