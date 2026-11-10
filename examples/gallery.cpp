/* The CUI component gallery app.
 *
 * The CCUI port of CUI/examples/gallery.c. The pages themselves are in
 * gallery_ui.cpp (the core component pages) and gallery_more.cpp (the newer
 * families), mirroring the two C source files. */
#include "gallery.hpp"

#include <ccui/app.hpp>

int main() {
    gallery::State state;
    gallery::init(state);

    cui_app_desc desc{};
    desc.title = "CUI Gallery";
    desc.width = 1240;
    desc.height = 820;
    desc.min_width = 720;
    desc.min_height = 480;

    return ccui::run(desc, [&](ccui::ContextRef ui) { gallery::frame(ui, state); });
}
