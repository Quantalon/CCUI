/*
 * CCUI tests: ownership, scopes, strings, state, textures and byte-identical
 * parity with the raw C API, including the CUI 1.4 instruments.
 */
#include <ccui/ccui.hpp>
#include <ccui/components.hpp>
#include <ccui/render.hpp>

#ifdef CCUI_TEST_APP
#include <ccui/app.hpp>
#endif

#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

int failures = 0;

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                         #condition);                                             \
            ++failures;                                                           \
        }                                                                         \
    } while (false)

constexpr int kWidth = 320;
constexpr int kHeight = 200;

void scene_c(cui_ctx* ui) {
    cui_box page{};
    page.pad = 16;
    page.gap = 8;
    cui_column_begin(ui, &page);
    cui_heading(ui, "Hello", 2);
    cui_text_ex(ui, "World", nullptr);

    cui_button_opts save{};
    save.variant = CUI_BUTTON_PRIMARY;
    (void)cui_button_ex(ui, "Save", &save);

    bool remember = true;
    (void)cui_checkbox_ex(ui, "Remember", &remember, nullptr);
    cui_box_end(ui);
}

void scene_ccui(ccui::ContextRef ui) {
    cui_box page{};
    page.pad = 16;
    page.gap = 8;
    auto column = ccui::column(ui, page);
    (void)column;

    ccui::heading(ui, "Hello", 2);
    ccui::text(ui, "World");

    ccui::ButtonOptions save{};
    save.variant = CUI_BUTTON_PRIMARY;
    (void)ccui::button(ui, "Save", &save);

    bool remember = true;
    (void)ccui::checkbox(ui, "Remember", remember);
}

void early_return_scene(ccui::ContextRef ui) {
    auto column = ccui::column(ui);
    (void)column;
    ccui::text(ui, "before the return");
    if (true) return;   // the Scope destructor must close the column
    ccui::text(ui, "unreachable");
}

/* The instruments, built through the raw C API and through CCUI, for the
 * parity comparison. The option structs hold the same values in both. */
const float kInstrumentValues[12] = {0, 4, 9, 18, 32, 41, 37, 28, 16, 8, 3, 1};
const float kInstrumentToday[12] = {0, 6, 12, 24, 38, 46, 40, 30, 18, 9, 4, 2};

void instrument_scene_c(cui_ctx* ui) {
    const cui_dot_series series[2] = {{kInstrumentValues, "Last", false},
                                      {kInstrumentToday, "Today", true}};
    const cui_chart_annotation notes[2] = {
        {CUI_ANNOTATION_Y, 0, 30, "SLO", nullptr, true},
        {CUI_ANNOTATION_X, 5, 0, "PEAK", "11:00", false},
    };
    cui_dot_chart_opts chart{};
    chart.height = 160;
    chart.x_min = 0;
    chart.x_max = 24;
    chart.x_units = CUI_AXIS_HOURS;
    chart.min = 0;
    chart.max = 60;
    chart.unit = "REQ/S";
    chart.annotations = notes;
    chart.annotation_count = 2;
    const cui_dot_chart_result plot = cui_dot_chart_ex(ui, "chart", series, 2, 12, &chart);
    (void)plot;

    double times[8] = {8, 10.75, 12.25};
    int count = 3;
    int selected = 1;
    cui_event_track_opts track{};
    track.step = 0.25;
    track.units = CUI_AXIS_HOURS;
    track.label_step = 6;
    track.selected = &selected;
    const cui_event_track_result events =
        cui_event_track_ex(ui, "track", times, &count, 8, 6, 30, &track);
    (void)events;

    cui_readout_opts figure{};
    figure.unit = "MG";
    figure.detail = "UNDER THE LINE";
    figure.size = CUI_SIZE_SM;
    cui_readout_ex(ui, "AT BED", "54", &figure);

    cui_dot_display_opts display{};
    display.pitch = 3;
    display.accent = true;
    cui_dot_display_ex(ui, "LAST CUP BY 10:45", &display);
}

void instrument_scene_ccui(ccui::ContextRef ui) {
    const ccui::DotSeries series[2] = {{kInstrumentValues, "Last", false},
                                       {kInstrumentToday, "Today", true}};
    const ccui::ChartAnnotation notes[2] = {
        {CUI_ANNOTATION_Y, 0, 30, "SLO", nullptr, true},
        {CUI_ANNOTATION_X, 5, 0, "PEAK", "11:00", false},
    };
    ccui::DotChartOptions chart{};
    chart.height = 160;
    chart.x_min = 0;
    chart.x_max = 24;
    chart.x_units = CUI_AXIS_HOURS;
    chart.min = 0;
    chart.max = 60;
    chart.unit = "REQ/S";
    chart.annotations = notes;
    chart.annotation_count = 2;
    const ccui::DotChartResult plot = ccui::dot_chart(ui, "chart", series, 2, 12, &chart);
    (void)plot;

    double times[8] = {8, 10.75, 12.25};
    int count = 3;
    int selected = 1;
    ccui::EventTrackOptions track{};
    track.step = 0.25;
    track.units = CUI_AXIS_HOURS;
    track.label_step = 6;
    track.selected = &selected;
    const ccui::EventTrackResult events =
        ccui::event_track(ui, "track", times, count, 8, 6, 30, &track);
    (void)events;

    ccui::ReadoutOptions figure{};
    figure.unit = "MG";
    figure.detail = "UNDER THE LINE";
    figure.size = CUI_SIZE_SM;
    ccui::readout(ui, "AT BED", "54", &figure);

    ccui::DotDisplayOptions display{};
    display.pitch = 3;
    display.accent = true;
    ccui::dot_display(ui, "LAST CUP BY 10:45", &display);
}

template <class Scene>
std::vector<unsigned char> render_scene(ccui::Context& ui, ccui::SwRenderer& renderer,
                                        Scene&& scene, int width = kWidth,
                                        int height = kHeight) {
    cui_set_viewport(ui.get(), static_cast<float>(width), static_cast<float>(height), 1.0f);
    cui_begin_frame(ui.get(), 0.0f);
    scene(ui.ref());
    cui_end_frame(ui.get());

    const cui_draw_data* data = cui_get_draw_data(ui.get());
    CHECK(data != nullptr);
    if (!data) return {};

    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
    renderer.render(data, pixels.data(), width, height, width * 4, CUI_SW_RGBA);
    return pixels;
}

void test_scene_and_render() {
    ccui::SwRenderer sw;
    sw.set_threads(1);
    CHECK(sw.valid());

    cui_ctx_desc desc{};
    desc.renderer = sw.iface();
    auto maybe = ccui::Context::try_create(desc);
    CHECK(maybe.has_value());
    if (!maybe) return;
    ccui::Context ui = std::move(*maybe);
    CHECK(static_cast<bool>(ui));
    cui_set_viewport(ui.get(), static_cast<float>(kWidth), static_cast<float>(kHeight), 1.0f);

    const std::string backing = "View text";
    const std::string_view view(backing.data(), 4);   // not required to be terminated

    {
        ccui::Frame frame(ui);
        auto column = ccui::column(ui);
        (void)column;
        ccui::heading(ui, "CCUI", 2);
        ccui::text(ui, view);
        ccui::text(ui, std::string("std::string"));
        ccui::text(ui, "literal");
        bool checked = false;
        ccui::checkbox(ui, "Check", checked);
        ccui::ButtonOptions primary{};
        primary.variant = CUI_BUTTON_PRIMARY;
        (void)ccui::button(ui, "Press", &primary);

        char name[32] = "hello";
        (void)ccui::input(ui, "name", name, nullptr);
        int choice = 0;
        (void)ccui::select(ui, "choice", {"Alpha", "Beta"}, choice);
    }

    auto data = ccui::draw_data(ui);
    CHECK(data);
    CHECK(data.vertex_count() > 0);
    CHECK(data.index_count() > 0);
    CHECK(data.command_count() > 0);
    CHECK(data.width_px() == kWidth);
    CHECK(data.height_px() == kHeight);

    std::vector<unsigned char> pixels(static_cast<std::size_t>(kWidth) * kHeight * 4);
    sw.render(data, pixels.data(), kWidth, kHeight, kWidth * 4, CUI_SW_RGBA);
    bool any_ink = false;
    for (unsigned char byte : pixels) {
        if (byte != 0) {
            any_ink = true;
            break;
        }
    }
    CHECK(any_ink);

    {
        ccui::Frame frame(ui);
        early_return_scene(ui);
    }
    CHECK(ccui::draw_data(ui).vertex_count() > 0);
}

void test_conditional_scope() {
    ccui::SwRenderer sw;
    cui_ctx_desc desc{};
    desc.renderer = sw.iface();
    auto maybe = ccui::Context::try_create(desc);
    CHECK(maybe.has_value());
    if (!maybe) return;
    ccui::Context ui = std::move(*maybe);

    {
        ccui::Frame frame(ui);
        bool closed = false;
        {
            auto dialog = ccui::dialog(ui, "Closed", closed);
            CHECK(!dialog);
        }

        bool opened = true;
        {
            auto dialog = ccui::dialog(ui, "Open", opened);
            CHECK(dialog.active());
            if (dialog) ccui::text(ui, "inside");
        }
    }
}

void test_identity_and_state() {
    ccui::SwRenderer sw;
    cui_ctx_desc desc{};
    desc.renderer = sw.iface();
    auto maybe = ccui::Context::try_create(desc);
    CHECK(maybe.has_value());
    if (!maybe) return;
    ccui::Context ui = std::move(*maybe);

    struct counter {
        int value = 0;
    };

    {
        ccui::Frame frame(ui);
        const cui_id id = ccui::make_id(ui, "counter");
        counter& first = ccui::state<counter>(ui, id);
        first.value = 7;
        counter& second = ccui::state<counter>(ui, id);
        CHECK(&first == &second);
        CHECK(second.value == 7);

        {
            auto scope = ccui::id_scope(ui, "group");
            (void)scope;
            CHECK(ccui::make_id(ui, "child") != 0);
        }
        {
            auto scope = ccui::disabled_scope(ui);
            (void)scope;
            CHECK(cui_is_disabled(ui.get()));
        }
        CHECK(!cui_is_disabled(ui.get()));
    }
}

void test_texture() {
    ccui::SwRenderer sw;
    cui_ctx_desc desc{};
    desc.renderer = sw.iface();
    auto maybe = ccui::Context::try_create(desc);
    CHECK(maybe.has_value());
    if (!maybe) return;
    ccui::Context ui = std::move(*maybe);

    unsigned char pixels[4 * 4 * 4];
    std::memset(pixels, 0x7f, sizeof pixels);
    ccui::Texture texture(ui, 4, 4, pixels);
    CHECK(texture);
    CHECK(texture.get() != 0);
}

void test_c_api_parity() {
    ccui::SwRenderer sw_c;
    ccui::SwRenderer sw_ccui;
    sw_c.set_threads(1);
    sw_ccui.set_threads(1);

    cui_ctx_desc desc_c{};
    desc_c.renderer = sw_c.iface();
    cui_ctx_desc desc_ccui{};
    desc_ccui.renderer = sw_ccui.iface();

    auto maybe_c = ccui::Context::try_create(desc_c);
    auto maybe_ccui = ccui::Context::try_create(desc_ccui);
    CHECK(maybe_c.has_value());
    CHECK(maybe_ccui.has_value());
    if (!maybe_c || !maybe_ccui) return;

    ccui::Context ui_c = std::move(*maybe_c);
    ccui::Context ui_ccui = std::move(*maybe_ccui);

    const auto raw = render_scene(ui_c, sw_c, [](ccui::ContextRef ui) { scene_c(ui.get()); });
    const auto wrapped = render_scene(ui_ccui, sw_ccui, [](ccui::ContextRef ui) { scene_ccui(ui); });

    CHECK(raw.size() == wrapped.size());
    CHECK(!raw.empty());
    if (raw.size() == wrapped.size() && !raw.empty()) {
        const bool same = std::memcmp(raw.data(), wrapped.data(), raw.size()) == 0;
        CHECK(same);
        if (!same) {
            std::size_t first = 0;
            while (first < raw.size() && raw[first] == wrapped[first]) ++first;
            std::fprintf(stderr, "first differing pixel byte: %zu\n", first);
        }
    }
}

void test_instruments_parity() {
    ccui::SwRenderer sw_c;
    ccui::SwRenderer sw_ccui;
    sw_c.set_threads(1);
    sw_ccui.set_threads(1);

    cui_ctx_desc desc_c{};
    desc_c.renderer = sw_c.iface();
    cui_ctx_desc desc_ccui{};
    desc_ccui.renderer = sw_ccui.iface();

    auto maybe_c = ccui::Context::try_create(desc_c);
    auto maybe_ccui = ccui::Context::try_create(desc_ccui);
    CHECK(maybe_c.has_value());
    CHECK(maybe_ccui.has_value());
    if (!maybe_c || !maybe_ccui) return;

    ccui::Context ui_c = std::move(*maybe_c);
    ccui::Context ui_ccui = std::move(*maybe_ccui);

    constexpr int width = 420;
    constexpr int height = 400;

    const auto raw = render_scene(
        ui_c, sw_c, [](ccui::ContextRef ui) { instrument_scene_c(ui.get()); }, width, height);
    const auto wrapped = render_scene(
        ui_ccui, sw_ccui, [](ccui::ContextRef ui) { instrument_scene_ccui(ui); }, width, height);

    CHECK(raw.size() == wrapped.size());
    CHECK(!raw.empty());
    if (raw.size() == wrapped.size() && !raw.empty()) {
        const bool same = std::memcmp(raw.data(), wrapped.data(), raw.size()) == 0;
        CHECK(same);
        if (!same) {
            std::size_t first = 0;
            while (first < raw.size() && raw[first] == wrapped[first]) ++first;
            std::fprintf(stderr, "first differing instrument pixel byte: %zu\n", first);
        }
    }
}

#ifdef CCUI_TEST_APP
void test_app_compile_only() {
    cui_app_desc desc{};
    desc.hidden = true;
    desc.continuous = true;
    desc.renderer = CUI_RENDERER_SOFTWARE;

    auto frame = [](ccui::ContextRef) {};
    if (false) {
        const int result = ccui::run(desc, frame);
        (void)result;
    }

    auto frame_with_app = [](ccui::App& app, ccui::ContextRef) { app.quit(); };
    if (false) {
        const int result = ccui::run(desc, frame_with_app);
        (void)result;
    }
}
#endif

} // namespace

int main() {
    test_scene_and_render();
    test_conditional_scope();
    test_identity_and_state();
    test_texture();
    test_c_api_parity();
    test_instruments_parity();
#ifdef CCUI_TEST_APP
    test_app_compile_only();
#endif

    if (failures != 0) {
        std::fprintf(stderr, "%d CCUI check(s) failed\n", failures);
        return 1;
    }
    std::printf("CCUI tests passed\n");
    return 0;
}
