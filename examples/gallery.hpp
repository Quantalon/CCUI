/* The component gallery: state, page registry and the shared page helpers.
 *
 * The C version of this example is CUI/examples/gallery_ui.h and
 * CUI/examples/gallery_more.h. */
#ifndef CCUI_EXAMPLE_GALLERY_HPP
#define CCUI_EXAMPLE_GALLERY_HPP

#include <ccui/ccui.hpp>

#include <cstddef>

namespace gallery {

enum Page {
    kOverview,
    kButtons,
    kInputs,
    kSelection,
    kNavigation,
    kOverlays,
    kFeedback,
    kData,
    kCharts,
    kPageCount
};

struct State {
    int page = kOverview;

    /* buttons */
    bool loading = false;
    int seg_view = 0;
    int seg_size = 0;

    /* inputs */
    char name[64] = {};
    char email[96] = {};
    char password[64] = {};
    char search[64] = {};
    char bio[512] = {};
    char amount_text[32] = {};
    double quantity = 0;
    cui_date date{};
    cui_color color{};

    /* selection */
    bool terms = false;
    bool newsletter = false;
    bool marketing = false;
    bool wifi = false;
    bool bluetooth = false;
    bool airplane = false;
    cui_rect bluetooth_rect{};
    int plan = 0;
    float volume = 0;
    float brightness = 0;
    float lo = 0;
    float hi = 0;
    int rating = 0;
    bool chips[6] = {};
    int framework = 0;
    int plan_card = 0;
    char tags[256] = {};
    char otp[8] = {};
    int country = 0;

    /* navigation */
    int tab = 0;
    int tab2 = 0;
    int page_index = 0;
    int step = 0;

    /* overlays */
    bool dialog_open = false;
    bool sheet_open = false;
    bool palette_open = false;
    bool confirm_open = false;
    bool drawer = false;

    /* data */
    bool acc[3] = {};
    bool tree_src = false;
    bool tree_ui = false;
    bool tree_assets = false;
    int selected_row = 0;
    cui_table_sort sort{};
    int selected_file = 0;
    int task_order[5] = {};

    /* app */
    bool dark = false;
    int accent = 0;
};

void init(State& state);
void frame(ccui::ContextRef ui, State& state);
const char* page_name(int page);
int page_total();

/* The extended pages live in gallery_more.cpp, mirroring gallery_more.c. */
int more_count();
const char* more_name(int page);
const char* more_icon(int page);
void more_page(ccui::ContextRef ui, int page);

/* A section heading with the larger space above it, so it reads as the start
 * of what follows. Both page files share it. */
inline void section(ccui::ContextRef ui, const char* title, const char* desc) {
    cui_box opts{};
    opts.gap = 4;
    opts.pad_top = 18;
    auto scope = ccui::column(ui, opts);
    ccui::heading(ui, title, 4);
    if (desc) ccui::secondary(ui, desc);
}

} // namespace gallery

#endif /* CCUI_EXAMPLE_GALLERY_HPP */
