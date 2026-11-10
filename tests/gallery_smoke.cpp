/* Gallery smoke test: builds every page headlessly with the software
 * renderer, so a page that stops building or produces an empty frame fails
 * without opening a window. The page sources are the ones the gallery example
 * uses (examples/gallery_ui.cpp and examples/gallery_more.cpp).
 *
 * It also opens each overlay and the narrow drawer, because those paths only
 * run when their state says so and the plain page pass would skip them. */
#include "gallery.hpp"

#include <ccui/render.hpp>

#include <cstdio>

namespace {

int failures = 0;

bool has_frame(ccui::Context& context) {
    const ccui::DrawDataView data = ccui::draw_data(context);
    return data && data.command_count() > 0;
}

/* Runs `count` frames of the current page/setup and reports an empty frame. */
bool build(ccui::Context& context, gallery::State& state, int count) {
    for (int frame = 0; frame < count; ++frame) {
        ccui::Frame current(context, 1.0f / 60.0f);
        gallery::frame(context, state);
    }
    if (!has_frame(context)) {
        std::printf("page %d (%s) produced no draw commands\n", state.page,
                    gallery::page_name(state.page));
        ++failures;
        return false;
    }
    return true;
}

void overlay(ccui::Context& context, gallery::State& state, const char* what) {
    if (build(context, state, 6)) std::printf("%s ok\n", what);
}

} // namespace

int main() {
    ccui::SwRenderer renderer;
    cui_ctx_desc desc{};
    desc.renderer = renderer.iface();

    auto context = ccui::Context::try_create(desc);
    if (!context) {
        std::printf("cannot create the context\n");
        return 1;
    }
    cui_set_viewport(context->get(), 1240, 820, 1.0f);

    gallery::State state;
    gallery::init(state);
    const int total = gallery::page_total();
    for (int page = 0; page < total; ++page) {
        state.page = page;
        if (build(*context, state, 3)) {
            std::printf("page %2d ok: %s\n", page, gallery::page_name(page));
        }
    }

    /* Overlays: each one only builds its body while its state says it is open. */
    state.page = gallery::kOverlays;
    state.dialog_open = true;
    overlay(*context, state, "dialog");
    state.dialog_open = false;
    state.confirm_open = true;
    overlay(*context, state, "confirm dialog");
    state.confirm_open = false;
    state.sheet_open = true;
    overlay(*context, state, "sheet");
    state.sheet_open = false;
    state.palette_open = true;
    state.page = gallery::kOverview;
    overlay(*context, state, "command palette");
    state.palette_open = false;

    /* Narrow layout: the sidebar becomes a drawer and the pages switch to the
     * compact paddings. */
    cui_set_viewport(context->get(), 640, 720, 1.0f);
    for (int page = 0; page < total; ++page) {
        state.page = page;
        (void)build(*context, state, 1);
    }
    state.page = gallery::kOverview;
    state.drawer = true;
    overlay(*context, state, "narrow drawer");
    std::printf("narrow layout done\n");

    if (failures != 0) {
        std::printf("%d gallery checks failed\n", failures);
        return 2;
    }
    return 0;
}
