/* Notes: a small but complete app. Split view, search, create, edit,
 * pin and delete notes, with keyboard shortcuts and a command palette.
 * On a phone the list and the editor take turns.
 *
 * The CCUI port of CUI/examples/notes.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {

constexpr int kMaxNotes = 64;

struct Note {
    char title[96] = {};
    char body[2048] = {};
    bool pinned = false;
    int tag = 0;
};

struct NotesApp {
    Note notes[kMaxNotes];
    int count = 0;
    int selected = 0;
    char query[64] = {};
    float split = 0.0f;
    bool palette = false;
    bool confirm_delete = false;
    bool dark = false;
    int filter = 0;
    bool one_pane = false;   // a phone: the list or the open note
    bool editing = false;
};

const char* const kTags[] = {"Personal", "Work", "Ideas"};

bool matches(const Note& n, const char* q) {
    if (!q[0]) return true;
    char hay[2200];
    char needle[64];
    std::snprintf(hay, sizeof hay, "%s %s", n.title, n.body);
    std::snprintf(needle, sizeof needle, "%s", q);
    for (char* p = hay; *p; ++p)
        *p = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
    for (char* p = needle; *p; ++p)
        *p = static_cast<char>(std::tolower(static_cast<unsigned char>(*p)));
    return std::strstr(hay, needle) != nullptr;
}

void add_note(NotesApp& a, const char* title, const char* body, int tag) {
    if (a.count >= kMaxNotes) return;
    Note& n = a.notes[a.count];
    n = Note{};
    std::snprintf(n.title, sizeof n.title, "%s", title);
    std::snprintf(n.body, sizeof n.body, "%s", body);
    n.tag = tag;
    a.selected = a.count++;
    a.editing = true;
}

void delete_selected(NotesApp& a) {
    if (a.selected < 0 || a.selected >= a.count) return;
    std::memmove(&a.notes[a.selected], &a.notes[a.selected + 1],
                 sizeof(Note) * static_cast<std::size_t>(a.count - a.selected - 1));
    --a.count;
    if (a.selected >= a.count) a.selected = a.count - 1;
}

void list_pane(ccui::ContextRef ui, NotesApp& a) {
    cui_box list_options{};
    list_options.width = CUI_FILL;
    list_options.height = CUI_FILL;
    list_options.bg = CUI_COLOR_SURFACE_MUTED;
    list_options.pad = 12.0f;
    list_options.gap = 10.0f;
    {
        auto list_scope = ccui::column(ui, list_options);

        cui_box header{};
        header.gap = 8.0f;
        header.pad_x = 4.0f;
        header.pad_top = 4.0f;
        {
            auto header_scope = ccui::row(ui, header);

            ccui::TextOptions title{};
            title.font = CUI_FONT_MEDIUM;
            title.size = 16.0f;
            title.width = CUI_FILL;
            title.nowrap = true;
            ccui::text(ui, "Notes", &title);

            ccui::ButtonOptions new_note{};
            new_note.tooltip = "New note";
            new_note.shortcut = "Ctrl N";
            if (ccui::icon_button(ui, CUI_ICON_SQUARE_PEN, &new_note))
                add_note(a, "Untitled", "", a.filter > 0 ? a.filter - 1 : 0);
        }

        ccui::InputOptions search{};
        search.placeholder = "Search notes";
        search.size = CUI_SIZE_SM;
        ccui::search(ui, "q", a.query, sizeof a.query, &search);

        static const char* filters[] = {"All", "Personal", "Work", "Ideas"};
        ccui::SegmentedOptions segmented{};
        segmented.size = CUI_SIZE_SM;
        segmented.full_width = true;
        ccui::segmented(ui, "filter", filters, 4, a.filter, &segmented);

        cui_scroll_opts scroll_options{};
        scroll_options.id = "list";
        scroll_options.gap = 2.0f;
        scroll_options.fade_edges = true;
        {
            auto scroll_scope = ccui::scroll(ui, scroll_options);

            int shown = 0;
            for (int pass = 0; pass < 2; ++pass) {
                for (int i = 0; i < a.count; ++i) {
                    Note& n = a.notes[i];
                    if ((pass == 0) != n.pinned) continue;
                    if (a.filter > 0 && n.tag != a.filter - 1) continue;
                    if (!matches(n, a.query)) continue;

                    /* one line of the note: its lines joined with a dot, list markers dropped */
                    char preview[160] = {};
                    int w = 0;
                    if (!n.body[0]) w = std::snprintf(preview, sizeof preview, "No content");
                    for (const char* p = n.body; *p && w < static_cast<int>(sizeof preview) - 8;) {
                        const char* e = std::strchr(p, '\n');
                        int len = e ? static_cast<int>(e - p) : static_cast<int>(std::strlen(p));
                        const char* q = p;
                        while (len > 0 && (*q == '-' || *q == '*' || *q == ' ')) {
                            ++q;
                            --len;
                        }
                        if (len > 0)
                            w += std::snprintf(preview + w, sizeof preview - static_cast<std::size_t>(w),
                                               "%s%.*s", w ? "  \xc2\xb7  " : "", len, q);
                        if (!e) break;
                        p = e + 1;
                    }

                    auto note_id = ccui::id_scope(ui, i);
                    ccui::ListItemOptions item{};
                    item.subtitle = preview;
                    item.selected = a.selected == i;
                    item.icon = n.pinned ? CUI_ICON_BOOKMARK : CUI_ICON_FILE_TEXT;
                    if (ccui::list_item(ui, n.title[0] ? n.title : "Untitled", &item)) {
                        a.selected = i;
                        a.editing = true;
                    }

                    if (auto note_menu = ccui::context_menu(ui, "note-menu")) {
                        ccui::MenuItemOptions pin{};
                        pin.icon = CUI_ICON_BOOKMARK;
                        if (ccui::menu_item(ui, n.pinned ? "Unpin" : "Pin to top", &pin))
                            n.pinned = !n.pinned;

                        ccui::MenuItemOptions duplicate{};
                        duplicate.icon = CUI_ICON_COPY;
                        if (ccui::menu_item(ui, "Duplicate", &duplicate))
                            add_note(a, n.title, n.body, n.tag);

                        ccui::menu_separator(ui);

                        ccui::MenuItemOptions remove{};
                        remove.icon = CUI_ICON_TRASH_2;
                        remove.danger = true;
                        if (ccui::menu_item(ui, "Delete", &remove)) {
                            a.selected = i;
                            a.confirm_delete = true;
                        }
                    }

                    ++shown;
                }
            }

            if (shown == 0) {
                ccui::EmptyOptions empty{};
                empty.icon = CUI_ICON_SEARCH;
                empty.description = "Try another search or create a note.";
                ccui::empty_state(ui, "No notes found", &empty);
            }
        }
    }
}

void editor_pane(ccui::App& app, ccui::ContextRef ui, NotesApp& a) {
    cui_box editor{};
    editor.width = CUI_FILL;
    editor.height = CUI_FILL;
    editor.pad_x = a.one_pane ? 16.0f : 40.0f;
    editor.pad_y = a.one_pane ? 16.0f : 28.0f;
    editor.gap = 16.0f;
    {
        auto editor_scope = ccui::column(ui, editor);

        if (a.selected < 0 || a.selected >= a.count) {
            ccui::spacer(ui);
            ccui::EmptyOptions empty{};
            empty.icon = CUI_ICON_NOTEBOOK_PEN;
            empty.description = "Pick a note on the left or start a new one.";
            empty.action = "New note";
            if (ccui::empty_state(ui, "Nothing selected", &empty))
                add_note(a, "Untitled", "", 0);
            ccui::spacer(ui);
            return;
        }

        Note& n = a.notes[a.selected];

        cui_box header{};
        header.gap = 8.0f;
        {
            auto header_scope = ccui::row(ui, header);

            if (a.one_pane) {
                ccui::ButtonOptions back{};
                back.tooltip = "All notes";
                if (ccui::icon_button(ui, CUI_ICON_CHEVRON_LEFT, &back)) a.editing = false;
            }

            ccui::BadgeOptions badge{};
            badge.tone = n.tag == 1 ? CUI_TONE_INFO : n.tag == 2 ? CUI_TONE_VIOLET : CUI_TONE_NEUTRAL;
            ccui::badge(ui, kTags[n.tag], &badge);

            ccui::TextOptions pinned{};
            pinned.size = 12.0f;
            pinned.color = CUI_COLOR_TEXT_MUTED;
            pinned.nowrap = true;
            pinned.width = CUI_FILL;
            ccui::text(ui, n.pinned ? "Pinned" : "", &pinned);

            ccui::ButtonOptions pin{};
            pin.tooltip = n.pinned ? "Unpin" : "Pin";
            pin.selected = n.pinned;
            pin.color = n.pinned ? CUI_COLOR_ACCENT : CUI_TRANSPARENT;
            if (ccui::icon_button(ui, CUI_ICON_BOOKMARK, &pin)) n.pinned = !n.pinned;

            ccui::MenuOptions actions{};
            actions.icon_only = true;
            actions.icon = CUI_ICON_ELLIPSIS;
            actions.placement = CUI_PLACE_BOTTOM_END;
            if (auto actions_scope = ccui::menu(ui, "Note actions", actions)) {
                for (int t = 0; t < 3; ++t) {
                    ccui::MenuItemOptions tag{};
                    tag.icon = CUI_ICON_TAG;
                    tag.checked = n.tag == t;
                    if (ccui::menu_item(ui, kTags[t], &tag)) n.tag = t;
                }

                ccui::menu_separator(ui);

                ccui::MenuItemOptions export_item{};
                export_item.icon = CUI_ICON_DOWNLOAD;
                if (ccui::menu_item(ui, "Export as text", &export_item)) {
                    char path[1024];
                    char name[128];
                    std::snprintf(name, sizeof name, "%s.txt", n.title[0] ? n.title : "note");

                    ccui::FileDialogOptions opts{};
                    opts.kind = CUI_FILE_SAVE;
                    opts.title = "Export note";
                    opts.filter_name = "Text";
                    opts.filter = "txt";
                    opts.default_name = name;
                    if (app.file_dialog(opts, path, sizeof path)) {
                        std::FILE* f = std::fopen(path, "wb");
                        if (f) {
                            std::fprintf(f, "%s\n\n%s\n", n.title, n.body);
                            std::fclose(f);
                            ccui::ToastOptions exported{};
                            exported.description = path;
                            exported.tone = CUI_TONE_SUCCESS;
                            ccui::toast(ui, "Note exported", &exported);
                        } else {
                            ccui::ToastOptions failed{};
                            failed.tone = CUI_TONE_DANGER;
                            ccui::toast(ui, "Could not write the file", &failed);
                        }
                    }
                }

                ccui::menu_separator(ui);

                ccui::MenuItemOptions remove{};
                remove.icon = CUI_ICON_TRASH_2;
                remove.danger = true;
                remove.shortcut = "Del";
                if (ccui::menu_item(ui, "Delete note", &remove)) a.confirm_delete = true;
            }
        }

        auto editor_id = ccui::id_scope(ui, a.selected);

        ccui::InputOptions title{};
        title.placeholder = "Title";
        title.size = CUI_SIZE_LG;
        ccui::input(ui, "title", n.title, sizeof n.title, &title);

        ccui::InputOptions body{};
        body.placeholder = "Start writing";
        body.height = -1.0f;
        ccui::textarea(ui, "body", n.body, sizeof n.body, &body);

        int words = 0;
        bool in_word = false;
        for (const char* p = n.body; *p; ++p) {   /* a word has a letter or digit in it, so list dashes do not count */
            const bool word = !std::isspace(static_cast<unsigned char>(*p));
            if (!word) {
                in_word = false;
                continue;
            }
            if (!in_word && std::isalnum(static_cast<unsigned char>(*p))) {
                ++words;
                in_word = true;
            }
        }
        ccui::textf(ui, "%d words  \xc2\xb7  %d characters", words,
                    static_cast<int>(std::strlen(n.body)));
    }
}

void frame(ccui::App& app, ccui::ContextRef ui, NotesApp& a) {
    if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_N)) add_note(a, "Untitled", "", 0);
    if (ccui::shortcut(ui, CUI_MOD_PRIMARY, CUI_KEY_K)) a.palette = true;
    if (!ccui::wants_keyboard(ui) && ccui::key_pressed(ui, CUI_KEY_DELETE) && a.count > 0)
        a.confirm_delete = true;
    a.one_pane = ccui::viewport_size(ui).x < 640.0f;

    cui_box page{};
    page.width = CUI_FILL;
    page.height = CUI_FILL;
    page.bg = CUI_COLOR_BACKGROUND;
    {
        auto page_scope = ccui::box(ui, page);

        if (!a.one_pane) {
            cui_split_opts split_options{};
            split_options.min_first = 240.0f;
            split_options.min_second = 360.0f;
            auto split_scope = ccui::split(ui, "split", a.split, split_options);
            list_pane(ui, a);
            ccui::split_next(ui);
            editor_pane(app, ui, a);
        } else if (a.editing && a.selected >= 0) {
            editor_pane(app, ui, a);
        } else {
            list_pane(ui, a);
        }
    }

    cui_dialog_opts dialog{};
    dialog.description = "The note will be removed permanently.";
    dialog.width = 380.0f;
    if (auto dialog_scope = ccui::dialog(ui, "Delete this note?", a.confirm_delete, dialog)) {
        auto footer = ccui::dialog_footer(ui);
        if (ccui::button(ui, "Cancel")) a.confirm_delete = false;

        ccui::ButtonOptions remove{};
        remove.variant = CUI_BUTTON_DANGER;
        if (ccui::button(ui, "Delete note", &remove)) {
            delete_selected(a);
            a.confirm_delete = false;
            ccui::toast(ui, "Note deleted");
        }
    }

    static const ccui::Command commands[] = {
        {"New note", CUI_ICON_SQUARE_PEN, "Notes", "Ctrl N"},
        {"Pin or unpin note", CUI_ICON_BOOKMARK, "Notes", nullptr},
        {"Delete note", CUI_ICON_TRASH_2, "Notes", "Del"},
        {"Toggle dark mode", CUI_ICON_MOON, "View", nullptr},
    };
    switch (ccui::command_palette(ui, a.palette, commands, 4)) {
        case 0: add_note(a, "Untitled", "", 0); break;
        case 1:
            if (a.selected >= 0) a.notes[a.selected].pinned = !a.notes[a.selected].pinned;
            break;
        case 2: a.confirm_delete = true; break;
        case 3:
            a.dark = ccui::theme_mode(ui) != CUI_THEME_DARK;
            ccui::set_theme(ui, a.dark ? CUI_THEME_DARK : CUI_THEME_LIGHT);
            break;
        default: break;
    }
}

}  // namespace

int main() {
    NotesApp state;
    state.split = 0.32f;
    add_note(state, "Launch checklist",
             "Ship the 1.0 release.\n\n- Final pass on docs\n- Record the demo video\n- Write the announcement post\n- Celebrate",
             1);
    add_note(state, "Reading list",
             "The Design of Everyday Things\nA Pattern Language\nThe Art of Computer Programming", 0);
    add_note(state, "App ideas",
             "A calm habit tracker with springy check marks. A tiny music player that lives in the menu bar.",
             2);
    add_note(state, "Meeting notes",
             "Discussed the roadmap for Q1. Focus on accessibility, keyboard support and docs.", 1);
    state.notes[0].pinned = true;
    state.selected = 0;
    state.editing = false;   /* a phone opens on the list */

    cui_app_desc desc{};
    desc.title = "Notes";
    desc.width = 1100;
    desc.height = 720;
    desc.accent = CUI_ACCENT_AMBER;

    return ccui::run(desc, [&](ccui::App& app, ccui::ContextRef ui) { frame(app, ui, state); });
}
