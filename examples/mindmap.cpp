/* Grove: a mind map. Ideas sit freely on a board that pans and zooms, hold
 * notes, checklists, a picture or a video link, and are joined by lines you
 * style and label. Pull a line from an idea's handle onto another idea to join
 * them, or onto empty space for a new idea; double-click empty space for one
 * too, right-click for a menu, and Alt with the arrows walks along the lines.
 * The panel on the right edits what is selected. It shows the board with its
 * lines, labels and context menu, and the components hosted inside its items.
 *
 * The C version of this example is CUI/examples/mindmap.c. */
#include <ccui/app.hpp>
#include <ccui/components.hpp>

#include <cstdio>
#include <cstring>

namespace {

constexpr int MAX_IDEAS = 64;
constexpr int MAX_LINES = 128;
constexpr int MAX_TASKS = 6;

enum idea_kind { KIND_NOTE, KIND_TASKS, KIND_PICTURE, KIND_VIDEO };

struct idea {
    bool alive;
    cui_rect rect;                       /* on the board, in canvas points; h 0 follows the content */
    char title[48];
    char note[160];
    idea_kind kind;
    int tone;                            /* index into tones[] */
    char tasks[MAX_TASKS][40];
    bool done[MAX_TASKS];
    int task_count;
    const char* url;                     /* a video's page, opened in the browser */
};

struct line {
    int id, from, to;
    char label[32];
    int path, dash;                      /* cui_board_path, cui_board_dash */
    bool arrow;
};

struct app_state {
    cui_node_view view;
    char name[48];
    idea ideas[MAX_IDEAS];
    line lines[MAX_LINES];
    int idea_count, line_count, next_line;
    int selected_idea, selected_line;    /* -1 when not exactly one */
    bool minimap, panel;
    bool started;                        /* the example map is made on the first frame */
    cui_texture picture, video;          /* this frame's, from pictures() */
};

const cui_tone tones[] = {CUI_TONE_NEUTRAL, CUI_TONE_ACCENT, CUI_TONE_INFO, CUI_TONE_VIOLET,
                          CUI_TONE_TEAL, CUI_TONE_ROSE, CUI_TONE_WARNING};
const char* const tone_names[] = {"Plain", "Accent", "Sky", "Violet", "Teal", "Rose", "Amber"};

int add_idea(app_state* a, float x, float y, const char* title, int tone) {
    if (a->idea_count >= MAX_IDEAS) return -1;
    const int i = a->idea_count++;
    idea* d = &a->ideas[i];
    std::memset(d, 0, sizeof *d);
    d->alive = true;
    d->rect = cui_rect{x, y, 180, 0};
    std::snprintf(d->title, sizeof d->title, "%s", title);
    d->tone = tone;
    return i;
}

int add_line(app_state* a, int from, int to, const char* label) {
    if (a->line_count >= MAX_LINES) return -1;
    line* l = &a->lines[a->line_count++];
    std::memset(l, 0, sizeof *l);
    l->id = a->next_line++;
    l->from = from;
    l->to = to;
    l->arrow = true;
    std::snprintf(l->label, sizeof l->label, "%s", label ? label : "");
    return l->id;
}

void remove_line(app_state* a, int id) {
    for (int k = 0; k < a->line_count; k++)
        if (a->lines[k].id == id) {
            a->lines[k] = a->lines[--a->line_count];
            return;
        }
}

void remove_idea(app_state* a, int i) {
    a->ideas[i].alive = false;
    for (int k = a->line_count - 1; k >= 0; k--)
        if (a->lines[k].from == i || a->lines[k].to == i)
            a->lines[k] = a->lines[--a->line_count];
}

void add_task(idea* d, const char* text, bool done) {
    if (d->task_count >= MAX_TASKS) return;
    std::snprintf(d->tasks[d->task_count], sizeof d->tasks[0], "%s", text);
    d->done[d->task_count++] = done;
}

void seed(app_state* a) {
    a->minimap = a->panel = true;
    a->next_line = 1;
    std::snprintf(a->name, sizeof a->name, "Summer festival");
    int c = add_idea(a, 290, 210, "Summer festival", 1);
    std::snprintf(a->ideas[c].note, sizeof a->ideas[c].note, "Two days in the park, end of July");
    int p = add_idea(a, 30, 30, "Program", 2);
    add_task(&a->ideas[p], "Book two bands", true);
    add_task(&a->ideas[p], "Open mic on Sunday", false);
    add_task(&a->ideas[p], "Kids' corner", false);
    a->ideas[p].kind = KIND_TASKS;
    int v = add_idea(a, 540, 20, "Venue", 4);
    a->ideas[v].kind = KIND_PICTURE;
    std::snprintf(a->ideas[v].note, sizeof a->ideas[v].note, "The meadow by the lake");
    int m = add_idea(a, 540, 280, "Teaser video", 5);
    a->ideas[m].kind = KIND_VIDEO;
    a->ideas[m].url = "https://www.youtube.com/results?search_query=summer+festival";
    int f = add_idea(a, 30, 330, "Food", 6);
    std::snprintf(a->ideas[f].note, sizeof a->ideas[f].note, "Three trucks, one of them vegan");
    int s = add_idea(a, 250, 440, "Ask the city about permits", 0);
    a->ideas[s].rect.w = 250;
    add_line(a, c, p, "first");
    add_line(a, c, v, nullptr);
    add_line(a, c, m, "after the venue");
    add_line(a, c, f, nullptr);
    add_line(a, f, s, nullptr);
    a->lines[a->line_count - 1].dash = CUI_BOARD_DASHED;
    a->lines[a->line_count - 1].arrow = false;
}

/* a small picture drawn in code, so the example needs no files: a sky, a sun and two hills */
cui_texture make_picture(cui_ctx* ui, bool night) {
    enum { W = 160, H = 90 };
    static unsigned char px[W * H * 4];
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            unsigned char* p = &px[(y * W + x) * 4];
            const float t = static_cast<float>(y) / H;
            int r = night ? static_cast<int>(30 + 40 * t) : static_cast<int>(120 + 100 * t);
            int g = night ? static_cast<int>(30 + 30 * t) : static_cast<int>(170 + 60 * t);
            int b = night ? static_cast<int>(70 + 40 * t) : 235;
            const float sx = x - 118.0f, sy = y - 26.0f;
            if (sx * sx + sy * sy < 120) {
                r = 255;
                g = night ? 240 : 210;
                b = night ? 200 : 90;
            }
            const float hill1 = 62 + 10 * static_cast<float>((x - 40) * (x - 40)) / 1600.0f;
            const float hill2 = 70 + 8 * static_cast<float>((x - 120) * (x - 120)) / 1600.0f;
            if (y > hill1) {
                r = night ? 30 : 90;
                g = night ? 60 : 150;
                b = night ? 40 : 80;
            }
            if (y > hill2) {
                r = night ? 20 : 60;
                g = night ? 45 : 120;
                b = night ? 30 : 60;
            }
            p[0] = static_cast<unsigned char>(r);
            p[1] = static_cast<unsigned char>(g);
            p[2] = static_cast<unsigned char>(b);
            p[3] = 255;
        }
    return cui_image_create(ui, W, H, px);
}

/* The two pictures belong to one context, so they live in its state store and
 * are freed with it. */
struct pictures_held {
    cui_texture picture, video;
};

void pictures_free(cui_ctx* ui, void* data) {
    pictures_held* p = static_cast<pictures_held*>(data);
    cui_image_destroy(ui, p->picture);
    cui_image_destroy(ui, p->video);
}

pictures_held* pictures(cui_ctx* ui) {
    const cui_id id = cui_make_id(ui, "grove-pictures");
    pictures_held* p = static_cast<pictures_held*>(cui_state(ui, id, sizeof *p));
    if (!p->picture) {
        p->picture = make_picture(ui, false);
        p->video = make_picture(ui, true);
        cui_state_on_free(ui, id, pictures_free);
    }
    return p;
}

/* what goes inside an idea: its title, then what its kind holds */
void idea_content(ccui::ContextRef ui, app_state* a, idea* d) {
    ccui::InlineEditOptions edit{};
    edit.width = CUI_FILL;
    ccui::inline_edit(ui, "##title", d->title, &edit);
    switch (d->kind) {
    case KIND_TASKS:
        for (int t = 0; t < d->task_count; t++) {
            auto id_scope = ccui::id_scope(ui, t);
            ccui::checkbox(ui, d->tasks[t], d->done[t]);
        }
        break;
    case KIND_PICTURE: {
        ccui::ImageOptions image{};
        image.width = CUI_FILL;
        image.height = CUI_PX(88);
        image.radius = 6;
        ccui::image(ui, a->picture, &image);
        break;
    }
    case KIND_VIDEO: {
        cui_box frame{};
        frame.dir = CUI_STACK;
        frame.width = CUI_FILL;
        frame.height = CUI_PX(88);
        frame.align = CUI_ALIGN_CENTER;
        frame.justify = CUI_JUSTIFY_CENTER;
        {
            auto frame_scope = ccui::box(ui, frame);
            ccui::ImageOptions image{};
            image.width = CUI_FILL;
            image.height = CUI_PX(88);
            image.radius = 6;
            ccui::image(ui, a->video, &image);
            cui_box chip{};
            chip.pad = 8;
            chip.radius = 18;
            chip.bg = CUI_RGBA(0x00000096);
            {
                auto chip_scope = ccui::box(ui, chip);
                ccui::icon(ui, CUI_ICON_PLAY, 18, CUI_RGB(0xffffff));
            }
        }
        ccui::ButtonOptions watch{};
        watch.size = CUI_SIZE_SM;
        watch.icon = CUI_ICON_EXTERNAL_LINK;
        watch.variant = CUI_BUTTON_OUTLINE;
        if (ccui::button(ui, "Watch on YouTube", &watch)) cui_app_open_url(d->url);
        break;
    }
    default: break;
    }
    if (d->note[0]) {
        ccui::TextOptions note{};
        note.size = 12;
        note.color = CUI_COLOR_TEXT_SECONDARY;
        ccui::text(ui, d->note, &note);
    }
}

void board(ccui::ContextRef ui, app_state* a) {
    a->selected_idea = a->selected_line = -1;
    int selected = 0;
    ccui::BoardOptions opts{};
    opts.height = CUI_FILL;
    opts.minimap = a->minimap;
    opts.snap = 4;
    {
        auto board_scope = ccui::board(ui, "map", a->view, &opts);
        if (board_scope) {
            /* what the person did, first, so a deleted idea is not built: the board
             * reports it, the app changes its data */
            int id, from, to;
            float x, y;
            while (ccui::board_item_deleted(ui, id)) a->ideas[id].alive = false;
            while (ccui::board_link_removed(ui, id)) remove_line(a, id);
            while (ccui::board_link_created(ui, from, to)) add_line(a, from, to, nullptr);
            while (ccui::board_link_dropped(ui, from, x, y)) {
                int n = add_idea(a, x - 90, y - 20, "New idea", a->ideas[from].tone);
                if (n >= 0) add_line(a, from, n, nullptr);
            }
            while (ccui::board_activated(ui, id, x, y))
                if (id < 0) add_idea(a, x - 90, y - 20, "New idea", 0);

            for (int i = 0; i < a->idea_count; i++) {
                idea* d = &a->ideas[i];
                if (!d->alive) continue;
                ccui::BoardItemOptions item{};
                item.tone = tones[d->tone];
                item.radius = d->kind == KIND_NOTE && !d->note[0] ? -1.0f : 0.0f;
                auto item_scope = ccui::board_item(ui, i, d->rect, &item);
                if (item_scope) {
                    auto id_scope = ccui::id_scope(ui, i);
                    idea_content(ui, a, d);
                }
                if (ccui::board_selected(ui, i)) {
                    selected++;
                    a->selected_idea = i;
                }
            }
            if (selected != 1) a->selected_idea = -1;
            for (int k = 0; k < a->line_count; k++) {
                line* l = &a->lines[k];
                ccui::BoardLinkOptions link{};
                link.path = static_cast<cui_board_path>(l->path);
                link.dash = static_cast<cui_board_dash>(l->dash);
                link.end_cap = l->arrow ? CUI_BOARD_CAP_ARROW : CUI_BOARD_CAP_NONE;
                link.tone = tones[a->ideas[l->to].tone];
                link.label_edit = l->label;
                link.label_cap = sizeof l->label;
                if (ccui::board_link(ui, l->id, l->from, l->to, &link)) a->selected_line = l->id;
            }
        }
    }
    ccui::BoardTarget t{};
    {
        auto menu = ccui::board_menu(ui, "map", t);
        if (menu) {
            ccui::MenuItemOptions plus{};
            plus.icon = CUI_ICON_PLUS;
            ccui::MenuItemOptions trash{};
            trash.icon = CUI_ICON_TRASH_2;
            trash.danger = true;
            if (t.item >= 0) {
                if (ccui::menu_item(ui, "Add an idea joined to it", &plus)) {
                    idea* d = &a->ideas[t.item];
                    int n = add_idea(a, d->rect.x + d->rect.w + 60, d->rect.y, "New idea", d->tone);
                    if (n >= 0) add_line(a, t.item, n, nullptr);
                }
                if (ccui::menu_item(ui, "Delete idea", &trash)) remove_idea(a, t.item);
            } else if (t.link >= 0) {
                if (ccui::menu_item(ui, "Delete line", &trash)) remove_line(a, t.link);
            } else if (ccui::menu_item(ui, "New idea here", &plus)) {
                add_idea(a, t.x - 90, t.y - 20, "New idea", 0);
            }
        }
    }
    ccui::CanvasControlsOptions zoom{};
    zoom.content = cui_rect{30, 20, 690, 500};
    ccui::canvas_controls(ui, "zoom", a->view, &zoom);
}

/* the panel: what is selected, or how to use the board */
void panel(ccui::ContextRef ui, app_state* a) {
    static const char* const kinds[] = {"Text", "List", "Image", "Video"};
    static const char* const paths[] = {"Curve", "Straight", "Elbow"};
    static const char* const dashes[] = {"Solid", "Dashed", "Dotted"};
    if (a->selected_idea >= 0) {
        idea* d = &a->ideas[a->selected_idea];
        ccui::heading(ui, "Idea", 4);
        ccui::InputOptions title{};
        title.label = "Title";
        ccui::input(ui, "title", d->title, &title);
        ccui::InputOptions note{};
        note.label = "Note";
        note.placeholder = "A line or two";
        ccui::textarea(ui, "note", d->note, &note);
        ccui::label(ui, "Holds");
        int kind = static_cast<int>(d->kind);
        ccui::SegmentedOptions segmented{};
        segmented.full_width = true;
        if (ccui::segmented(ui, "kind", kinds, 4, kind, &segmented)) {
            d->kind = static_cast<idea_kind>(kind);
            if (d->kind == KIND_TASKS && d->task_count == 0) add_task(d, "First step", false);
            if (d->kind == KIND_VIDEO && !d->url) d->url = "https://www.youtube.com/";
        }
        if (d->kind == KIND_TASKS && d->task_count < MAX_TASKS) {
            ccui::ButtonOptions add{};
            add.icon = CUI_ICON_PLUS;
            add.size = CUI_SIZE_SM;
            if (ccui::button(ui, "Add a task", &add)) add_task(d, "Next step", false);
        }
        ccui::label(ui, "Color");
        cui_box colors{};
        colors.gap = 6;
        colors.wrap = true;
        {
            auto colors_scope = ccui::row(ui, colors);
            for (int k = 0; k < static_cast<int>(sizeof tones / sizeof tones[0]); k++) {
                auto id_scope = ccui::id_scope(ui, k);
                ccui::ButtonOptions tone{};
                tone.size = CUI_SIZE_SM;
                tone.selected = d->tone == k;
                tone.variant = CUI_BUTTON_OUTLINE;
                if (ccui::button(ui, tone_names[k], &tone)) d->tone = k;
            }
        }
        ccui::ButtonOptions remove{};
        remove.icon = CUI_ICON_TRASH_2;
        remove.variant = CUI_BUTTON_GHOST;
        if (ccui::button(ui, "Delete idea", &remove)) remove_idea(a, a->selected_idea);
    } else if (a->selected_line >= 0) {
        line* l = nullptr;
        for (int k = 0; k < a->line_count; k++)
            if (a->lines[k].id == a->selected_line) l = &a->lines[k];
        if (!l) return;
        ccui::heading(ui, "Line", 4);
        ccui::InputOptions label{};
        label.label = "Label";
        label.placeholder = "What joins them";
        ccui::input(ui, "label", l->label, &label);
        ccui::label(ui, "Path");
        ccui::SegmentedOptions segmented{};
        segmented.full_width = true;
        ccui::segmented(ui, "path", paths, 3, l->path, &segmented);
        ccui::label(ui, "Stroke");
        ccui::segmented(ui, "dash", dashes, 3, l->dash, &segmented);
        ccui::checkbox(ui, "Arrowhead", l->arrow);
        ccui::ButtonOptions remove{};
        remove.icon = CUI_ICON_TRASH_2;
        remove.variant = CUI_BUTTON_GHOST;
        if (ccui::button(ui, "Delete line", &remove)) remove_line(a, l->id);
    } else {
        int ideas = 0;
        for (int i = 0; i < a->idea_count; i++) ideas += a->ideas[i].alive;
        char count[64];
        std::snprintf(count, sizeof count, "%d ideas, %d lines", ideas, a->line_count);
        ccui::heading(ui, "Map", 4);
        ccui::secondary(ui, count);
        ccui::separator(ui);
        static const char* const tips[] = {
            "Pull a line from an idea's handle onto another idea, or onto empty space for a new one",
            "Double-click empty space for a new idea",
            "Click a title or a label to rename it",
            "Right-click for a menu",
            "Drag empty space to pan, Shift and drag to select several",
            "Alt and the arrows walk along the lines",
        };
        ccui::TextOptions tip{};
        tip.size = 13;
        tip.color = CUI_COLOR_TEXT_SECONDARY;
        for (int k = 0; k < static_cast<int>(sizeof tips / sizeof tips[0]); k++)
            ccui::text(ui, tips[k], &tip);
    }
}

void frame(ccui::ContextRef ui, app_state* a) {
    if (!a->started) {
        seed(a);
        a->started = true;
    }
    pictures_held* held = pictures(ui.get());
    a->picture = held->picture;
    a->video = held->video;
    const bool narrow = ccui::viewport_size(ui).x < 800;   /* a phone or a small window: the board alone */

    cui_box root{};
    root.width = CUI_FILL;
    root.height = CUI_FILL;
    root.bg = CUI_COLOR_BACKGROUND;
    {
        auto root_scope = ccui::column(ui, root);
        cui_box bar{};
        bar.width = CUI_FILL;
        bar.pad_x = 16;
        bar.pad_y = 10;
        bar.gap = 10;
        bar.align = CUI_ALIGN_CENTER;
        {
            auto bar_scope = ccui::row(ui, bar);
            ccui::icon(ui, CUI_ICON_SPARKLES, 18, CUI_COLOR_ACCENT);
            ccui::TextOptions brand{};
            brand.font = CUI_FONT_MEDIUM;
            ccui::text(ui, "Grove", &brand);
            cui_box name_box{};
            name_box.width = CUI_FILL;
            {
                auto name_scope = ccui::box(ui, name_box);
                ccui::inline_edit(ui, "name", a->name);
            }
            ccui::ButtonOptions new_idea{};
            new_idea.icon = CUI_ICON_PLUS;
            new_idea.variant = CUI_BUTTON_PRIMARY;
            if (ccui::button(ui, "New idea", &new_idea)) {
                const cui_vec2 c{(300 - a->view.x) / (a->view.zoom > 0 ? a->view.zoom : 1),
                                 (200 - a->view.y) / (a->view.zoom > 0 ? a->view.zoom : 1)};
                add_idea(a, c.x, c.y, "New idea", 0);
            }
            ccui::ButtonOptions minimap{};
            minimap.tooltip = "Minimap";
            minimap.selected = a->minimap;
            if (ccui::icon_button(ui, CUI_ICON_COMPASS, &minimap)) a->minimap = !a->minimap;
            if (!narrow) {
                ccui::ButtonOptions side_panel{};
                side_panel.tooltip = "Panel";
                side_panel.selected = a->panel;
                if (ccui::icon_button(ui, CUI_ICON_PANEL_LEFT, &side_panel)) a->panel = !a->panel;
            }
        }
        ccui::separator(ui);
        cui_box split{};
        split.width = CUI_FILL;
        split.height = CUI_FILL;
        {
            auto split_scope = ccui::row(ui, split);
            cui_box board_box{};
            board_box.width = CUI_FILL;
            board_box.height = CUI_FILL;
            board_box.pad = 12;
            board_box.dir = CUI_STACK;
            {
                auto board_box_scope = ccui::box(ui, board_box);
                board(ui, a);
            }
            if (a->panel && !narrow) {
                ccui::separator(ui);
                cui_box side{};
                side.width = CUI_PX(320);
                side.height = CUI_FILL;
                side.pad = 16;
                side.gap = 10;
                side.scroll_y = true;
                {
                    auto side_scope = ccui::column(ui, side);
                    panel(ui, a);
                }
            }
        }
    }
}

} // namespace

int main() {
    static app_state a;
    cui_app_desc desc{};
    desc.title = "Grove";
    desc.width = 1280;
    desc.height = 800;
    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, &a); });
}
