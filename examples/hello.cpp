/* The smallest CCUI app: a column, some text, a switch and a button.
 *
 * The C version of this example is CUI/examples/hello.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

int main() {
    bool notifications = true;
    int clicks = 0;

    cui_app_desc desc{};
    desc.title = "Hello";
    desc.width = 420;
    desc.height = 300;

    return ccui::run(desc, [&](ccui::ContextRef ui) {
        cui_box page{};
        page.pad = 32;
        page.gap = 16;
        page.width = CUI_FILL;

        auto column = ccui::column(ui, page);
        ccui::heading(ui, "Hello, CUI", 2);
        ccui::secondary(ui, "A native window, a few components and no dependencies.");
        ccui::toggle(ui, "Notifications", notifications);

        cui_box row_opts{};
        row_opts.gap = 8;
        {
            auto row = ccui::row(ui, row_opts);
            ccui::ButtonOptions primary{};
            primary.variant = CUI_BUTTON_PRIMARY;
            if (ccui::button(ui, "Click me", &primary)) ++clicks;
            ccui::textf(ui, "Clicked %d times", clicks);
        }
    });
}
