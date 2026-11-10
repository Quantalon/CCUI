/* A to-do list: your own data as the state, a list that grows, a filter, a
 * confirmation dialog and saving to a file.
 *
 * The C version of this example is CUI/examples/todo.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdio>
#include <cstring>

namespace {

constexpr int kMaxTasks = 200;

struct Task {
    char title[96] = {};
    bool done = false;
};

struct AppState {
    Task tasks[kMaxTasks];
    int count = 0;
    char draft[96] = {};
    int filter = 0;   // 0 all, 1 open, 2 done
    bool confirm_clear = false;
    char path[512] = {};
};

/* One task a line: "x Buy milk" when done, "- Buy milk" when not. */
void save(const AppState& a) {
    if (!a.path[0]) return;
    std::FILE* f = std::fopen(a.path, "w");
    if (!f) return;
    for (int i = 0; i < a.count; ++i)
        std::fprintf(f, "%c %s\n", a.tasks[i].done ? 'x' : '-', a.tasks[i].title);
    std::fclose(f);
}

void load(AppState& a) {
    std::FILE* f = std::fopen(a.path, "r");
    if (!f) return;
    char line[128];
    while (a.count < kMaxTasks && std::fgets(line, sizeof line, f)) {
        line[std::strcspn(line, "\r\n")] = 0;
        if (std::strlen(line) < 3) continue;
        Task& t = a.tasks[a.count++];
        t.done = line[0] == 'x';
        std::snprintf(t.title, sizeof t.title, "%.95s", line + 2);
    }
    std::fclose(f);
}

bool add_task(AppState& a) {
    if (!a.draft[0] || a.count >= kMaxTasks) return false;
    Task& t = a.tasks[a.count++];
    std::snprintf(t.title, sizeof t.title, "%s", a.draft);
    t.done = false;
    a.draft[0] = 0;
    return true;
}

void frame(ccui::ContextRef ui, AppState& a) {
    bool changed = false;
    int done = 0;
    for (int i = 0; i < a.count; ++i) done += a.tasks[i].done;

    cui_box page{};
    page.width = CUI_FILL;
    page.height = CUI_FILL;
    page.align = CUI_ALIGN_CENTER;
    page.bg = CUI_COLOR_BACKGROUND;
    {
        auto page_scope = ccui::column(ui, page);

        cui_box body{};
        body.width = CUI_FILL;
        body.max_width = 560;
        body.height = CUI_FILL;
        body.pad = 24;
        body.gap = 16;
        {
            auto body_scope = ccui::column(ui, body);

            cui_box header{};
            header.gap = 12;
            header.align = CUI_ALIGN_END;
            {
                auto header_scope = ccui::row(ui, header);
                ccui::heading(ui, "To do", 2);
                ccui::spacer(ui);
                ccui::textf(ui, "%d open, %d done", a.count - done, done);
            }

            /* Add: Enter in the field or the button. */
            cui_box add_row{};
            add_row.gap = 8;
            {
                auto add_scope = ccui::row(ui, add_row);
                ccui::InputOptions new_task{};
                new_task.placeholder = "Add a task";
                new_task.width = CUI_FILL;
                const int typed = ccui::input(ui, "new-task", a.draft, &new_task);

                ccui::ButtonOptions add{};
                add.variant = CUI_BUTTON_PRIMARY;
                add.icon = CUI_ICON_PLUS;
                add.disabled = !a.draft[0];
                const bool pressed = ccui::button(ui, "Add", &add);
                if ((typed & CUI_SUBMITTED) || pressed) changed |= add_task(a);
            }

            cui_box filter_row{};
            filter_row.gap = 8;
            filter_row.align = CUI_ALIGN_CENTER;
            {
                auto filter_scope = ccui::row(ui, filter_row);
                static const char* filters[] = {"All", "Open", "Done"};
                ccui::segmented(ui, "filter", filters, 3, a.filter);

                ccui::spacer(ui);

                ccui::ButtonOptions clear{};
                clear.variant = CUI_BUTTON_GHOST;
                clear.disabled = done == 0;
                if (ccui::button(ui, "Clear done", &clear)) a.confirm_clear = true;
            }

            /* The list: each row gets an id scope, so two tasks can share a title. */
            int remove = -1;
            int shown = 0;
            cui_scroll_opts list{};
            list.id = "tasks";
            list.width = CUI_FILL;
            list.height = CUI_FILL;
            list.gap = 2;
            {
                auto list_scope = ccui::scroll(ui, list);
                for (int i = 0; i < a.count; ++i) {
                    Task& t = a.tasks[i];
                    if ((a.filter == 1 && t.done) || (a.filter == 2 && !t.done)) continue;
                    ++shown;

                    auto row_id = ccui::id_scope(ui, i);
                    cui_box task_row{};
                    task_row.gap = 8;
                    task_row.align = CUI_ALIGN_CENTER;
                    task_row.width = CUI_FILL;
                    {
                        auto row_scope = ccui::row(ui, task_row);
                        if (ccui::checkbox(ui, t.title, t.done)) changed = true;
                        ccui::spacer(ui);

                        ccui::ButtonOptions remove_button{};
                        remove_button.tooltip = "Delete";
                        remove_button.variant = CUI_BUTTON_GHOST;
                        remove_button.size = CUI_SIZE_SM;
                        if (ccui::icon_button(ui, CUI_ICON_X, &remove_button)) remove = i;
                    }
                }

                if (!shown) {
                    ccui::EmptyOptions empty{};
                    empty.icon = CUI_ICON_LIST_CHECKS;
                    empty.description =
                        a.count ? "No task matches this filter." : "Type one above and press Enter.";
                    ccui::empty_state(ui, a.count ? "Nothing here" : "No tasks yet", &empty);
                }
            }

            /* After the loop, so the rows built this frame stay in step with the array. */
            if (remove >= 0) {
                std::memmove(&a.tasks[remove], &a.tasks[remove + 1],
                             sizeof(Task) * static_cast<std::size_t>(a.count - remove - 1));
                --a.count;
                changed = true;
            }
        }
    }

    /* A dialog is drawn while its bool is true; closing it sets the bool false. */
    cui_dialog_opts dialog{};
    dialog.description = "They are removed from the list and from the file.";
    dialog.width = 380;
    {
        auto dialog_scope = ccui::dialog(ui, "Clear finished tasks?", a.confirm_clear, dialog);
        if (dialog_scope) {
            {
                auto footer = ccui::dialog_footer(ui);
                if (ccui::button(ui, "Cancel")) a.confirm_clear = false;

                ccui::ButtonOptions clear{};
                clear.variant = CUI_BUTTON_DANGER;
                if (ccui::button(ui, "Clear", &clear)) {
                    int kept = 0;
                    for (int i = 0; i < a.count; ++i)
                        if (!a.tasks[i].done) a.tasks[kept++] = a.tasks[i];
                    a.count = kept;
                    a.confirm_clear = false;
                    changed = true;
                    ccui::toast(ui, "Finished tasks cleared");
                }
            }
        }
    }

    if (changed) save(a);
}

}  // namespace

int main() {
    AppState state;
    std::snprintf(state.path, sizeof state.path, "todo.txt");
    load(state);

    cui_app_desc desc{};
    desc.title = "To do";
    desc.width = 520;
    desc.height = 640;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
