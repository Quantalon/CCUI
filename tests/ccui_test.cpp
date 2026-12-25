/*
 * CCUI tests: ownership, scopes, strings, state, textures and byte-identical
 * parity with the raw C API, including the CUI 1.4 instruments, the CUI 1.5
 * dither components and the CUI 1.6 board and title bar, plus a build of every
 * component wrapper CUI 1.5 and 1.6 added.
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

/* The CUI 1.5 dither components, built through the raw C API and through CCUI.
 * With dt 0 and the frame clock at 0 both sides draw the same still frame. */
const float kDitherOne[8] = {12, 18, 14, 22, 26, 19, 24, 28};
const float kDitherTwo[8] = {8, 10, 12, 13, 15, 12, 14, 16};
const char* const kDitherLabels[8] = {"A", "B", "C", "D", "E", "F", "G", "H"};
const cui_color kNoColor = {0, 0, 0, 0};

void dither_scene_c(cui_ctx* ui) {
    cui_progress_opts bar{};
    bar.label = "Exporting clip.mp4";
    bar.show_value = true;
    bar.dither = true;
    cui_progress_ex(ui, 0.62f, &bar);

    const cui_meter_part parts[3] = {{"Photos", 70, kNoColor, 0},
                                     {"Video", 40, kNoColor, 0},
                                     {"Docs", 20, kNoColor, 0}};
    cui_pattern_meter_opts meter{};
    meter.total = 160;
    meter.label = "Storage";
    meter.unit = "GB";
    (void)cui_pattern_meter_ex(ui, "storage", parts, 3, &meter);

    cui_spinner_opts comet{};
    comet.style = CUI_SPINNER_COMET;
    cui_spinner_ex(ui, 32, &comet);
    cui_spinner_opts radar{};
    radar.style = CUI_SPINNER_RADAR;
    cui_spinner_ex(ui, 32, &radar);

    cui_skeleton_group_opts group{};
    group.dither = true;
    group.gap = 8;
    cui_skeleton_group_begin_ex(ui, &group);
    cui_skeleton(ui, CUI_FILL, 10);
    cui_skeleton(ui, CUI_PCT(60), 10);
    cui_skeleton_group_end(ui);

    cui_status_spinner_opts status{};
    status.size = 20;
    (void)cui_status_spinner_ex(ui, "save", CUI_STATUS_SUCCESS, &status);

    const cui_series series[2] = {{"One", kDitherOne, 8, kNoColor},
                                  {"Two", kDitherTwo, 8, kNoColor}};
    cui_chart_opts chart{};
    chart.labels = kDitherLabels;
    chart.label_count = 8;
    chart.dither = true;
    chart.stacked = true;
    chart.height = 120;
    cui_line_chart_ex(ui, "dither-area", series, 2, &chart);
}

void dither_scene_ccui(ccui::ContextRef ui) {
    ccui::ProgressOptions bar{};
    bar.label = "Exporting clip.mp4";
    bar.show_value = true;
    bar.dither = true;
    ccui::progress(ui, 0.62f, &bar);

    const ccui::MeterPart parts[3] = {{"Photos", 70, kNoColor, 0},
                                      {"Video", 40, kNoColor, 0},
                                      {"Docs", 20, kNoColor, 0}};
    ccui::PatternMeterOptions meter{};
    meter.total = 160;
    meter.label = "Storage";
    meter.unit = "GB";
    (void)ccui::pattern_meter(ui, "storage", parts, 3, &meter);

    ccui::SpinnerOptions comet{};
    comet.style = CUI_SPINNER_COMET;
    ccui::spinner(ui, 32, &comet);
    ccui::SpinnerOptions radar{};
    radar.style = CUI_SPINNER_RADAR;
    ccui::spinner(ui, 32, &radar);

    ccui::SkeletonGroupOptions group{};
    group.dither = true;
    group.gap = 8;
    {
        auto skeleton_scope = ccui::skeleton_group(ui, group);
        ccui::skeleton(ui, CUI_FILL, 10);
        ccui::skeleton(ui, CUI_PCT(60), 10);
    }

    ccui::StatusSpinnerOptions status{};
    status.size = 20;
    (void)ccui::status_spinner(ui, "save", CUI_STATUS_SUCCESS, &status);

    const ccui::Series series[2] = {{"One", kDitherOne, 8, kNoColor},
                                    {"Two", kDitherTwo, 8, kNoColor}};
    ccui::ChartOptions chart{};
    chart.labels = kDitherLabels;
    chart.label_count = 8;
    chart.dither = true;
    chart.stacked = true;
    chart.height = 120;
    ccui::line_chart(ui, "dither-area", series, 2, &chart);
}

/* The CUI 1.6 board and title bar, built through the raw C API and through
 * CCUI. Pan and zoom start at the same place on both sides. */
void board_scene_c(cui_ctx* ui) {
    cui_node_view view = {0.0f, 0.0f, 1.0f};
    cui_rect alpha = {16.0f, 16.0f, 140.0f, 0.0f};
    cui_rect beta = {190.0f, 80.0f, 140.0f, 0.0f};

    cui_board_opts board{};
    board.height = CUI_PX(220);
    board.minimap = true;
    board.snap = 8.0f;
    if (cui_board_begin_ex(ui, "board", &view, &board)) {
        cui_board_item_opts item{};
        item.tone = CUI_TONE_INFO;
        if (cui_board_item_begin_ex(ui, 1, &alpha, &item)) {
            cui_text_ex(ui, "Alpha", nullptr);
            cui_board_item_end(ui);
        }
        item.tone = CUI_TONE_TEAL;
        if (cui_board_item_begin_ex(ui, 2, &beta, &item)) {
            cui_text_ex(ui, "Beta", nullptr);
            cui_board_item_end(ui);
        }
        cui_board_link_opts link{};
        link.path = CUI_BOARD_ELBOW;
        link.dash = CUI_BOARD_DASHED;
        link.start_cap = CUI_BOARD_CAP_DOT;
        link.end_cap = CUI_BOARD_CAP_ARROW;
        link.label = "makes";
        link.width = 2.0f;
        (void)cui_board_link_ex(ui, 10, 1, 2, &link);
        cui_board_end(ui);
    }

    cui_title_bar_opts bar{};
    bar.icon = CUI_ICON_NOTEBOOK_PEN;
    bar.title = "Board";
    cui_title_bar_begin(ui, "title", &bar);
    cui_text_ex(ui, "Controls", nullptr);
    cui_title_bar_end(ui);
}

void board_scene_ccui(ccui::ContextRef ui) {
    ccui::NodeView view = {0.0f, 0.0f, 1.0f};
    cui_rect alpha = {16.0f, 16.0f, 140.0f, 0.0f};
    cui_rect beta = {190.0f, 80.0f, 140.0f, 0.0f};

    ccui::BoardOptions board{};
    board.height = CUI_PX(220);
    board.minimap = true;
    board.snap = 8.0f;
    {
        auto scope = ccui::board(ui, "board", view, &board);
        if (scope) {
            ccui::BoardItemOptions item{};
            item.tone = CUI_TONE_INFO;
            {
                auto first = ccui::board_item(ui, 1, alpha, &item);
                if (first) ccui::text(ui, "Alpha");
            }
            item.tone = CUI_TONE_TEAL;
            {
                auto second = ccui::board_item(ui, 2, beta, &item);
                if (second) ccui::text(ui, "Beta");
            }
            ccui::BoardLinkOptions link{};
            link.path = CUI_BOARD_ELBOW;
            link.dash = CUI_BOARD_DASHED;
            link.start_cap = CUI_BOARD_CAP_DOT;
            link.end_cap = CUI_BOARD_CAP_ARROW;
            link.label = "makes";
            link.width = 2.0f;
            (void)ccui::board_link(ui, 10, 1, 2, &link);
        }
    }

    ccui::TitleBarOptions bar{};
    bar.icon = CUI_ICON_NOTEBOOK_PEN;
    bar.title = "Board";
    {
        auto scope = ccui::title_bar(ui, "title", &bar);
        ccui::text(ui, "Controls");
    }
}

template <class Scene>
std::vector<unsigned char> render_scene(ccui::Context& ui, ccui::SwRenderer& renderer,
                                        Scene&& scene, int width = kWidth,
                                        int height = kHeight) {    cui_set_viewport(ui.get(), static_cast<float>(width), static_cast<float>(height), 1.0f);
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

void test_dither_parity() {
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

    constexpr int width = 440;
    constexpr int height = 520;

    const auto raw = render_scene(
        ui_c, sw_c, [](ccui::ContextRef ui) { dither_scene_c(ui.get()); }, width, height);
    const auto wrapped = render_scene(
        ui_ccui, sw_ccui, [](ccui::ContextRef ui) { dither_scene_ccui(ui); }, width, height);

    CHECK(raw.size() == wrapped.size());
    CHECK(!raw.empty());
    if (raw.size() == wrapped.size() && !raw.empty()) {
        const bool same = std::memcmp(raw.data(), wrapped.data(), raw.size()) == 0;
        CHECK(same);
        if (!same) {
            std::size_t first = 0;
            while (first < raw.size() && raw[first] == wrapped[first]) ++first;
            std::fprintf(stderr, "first differing dither pixel byte: %zu\n", first);
        }
    }
}

void test_board_parity() {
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

    constexpr int width = 480;
    constexpr int height = 400;

    const auto raw = render_scene(
        ui_c, sw_c, [](ccui::ContextRef ui) { board_scene_c(ui.get()); }, width, height);
    const auto wrapped = render_scene(
        ui_ccui, sw_ccui, [](ccui::ContextRef ui) { board_scene_ccui(ui); }, width, height);

    CHECK(raw.size() == wrapped.size());
    CHECK(!raw.empty());
    if (raw.size() == wrapped.size() && !raw.empty()) {
        const bool same = std::memcmp(raw.data(), wrapped.data(), raw.size()) == 0;
        CHECK(same);
        if (!same) {
            std::size_t first = 0;
            while (first < raw.size() && raw[first] == wrapped[first]) ++first;
            std::fprintf(stderr, "first differing board pixel byte: %zu\n", first);
        }
    }
}

/* Builds every wrapper CUI 1.5 added, so a header that drifts from the C API
 * stops compiling, and checks the few whose result is observable. */
void test_cui_15_wrappers() {
    ccui::SwRenderer sw;
    sw.set_threads(1);
    cui_ctx_desc desc{};
    desc.renderer = sw.iface();
    auto maybe = ccui::Context::try_create(desc);
    CHECK(maybe.has_value());
    if (!maybe) return;
    ccui::Context ui = std::move(*maybe);
    ccui::ContextRef ref = ui.ref();
    cui_set_viewport(ui.get(), 480.0f, 640.0f, 1.0f);

    /* Frame helper functions. */
    {
        ccui::Frame frame(ui);

        char* const copy = ccui::frame_strdup(ref, "frame arena");
        CHECK(copy != nullptr && std::strcmp(copy, "frame arena") == 0);
        int* const numbers = ccui::frame_alloc<int>(ref, 4);
        CHECK(numbers != nullptr);
        if (numbers) CHECK(numbers[0] == 0 && numbers[3] == 0);

        CHECK(ccui::touch_count(ref) == 0);
        CHECK(!ccui::touch_down(ref));
        CHECK(!ccui::touch_pressed(ref));
        CHECK(!ccui::touch_released(ref));
        (void)ccui::touch_pos(ref);
        ccui::input_touch(ref, 0, true, 10.0f, 20.0f);
        ccui::input_touch_move(ref, 0, 12.0f, 22.0f);
        ccui::input_touch_cancel(ref, 0);

        ccui::set_clipboard_text(ref, "ccui");
        CHECK(ccui::get_clipboard_text(ref) != nullptr);

        ccui::set_cursor(ref, CUI_CURSOR_HAND);
        (void)ccui::get_cursor(ref);

        CHECK(!ccui::key_action_down(ref, CUI_KEY_TAB));
        CHECK(!ccui::input_repeated(ref));

        const cui_id pane = ccui::make_id(ref, "pane");
        {
            auto scope = ccui::focus_scope(ref, pane, true);
            (void)ccui::focused_id(ref);
        }
        ccui::request_component_focus(ref, pane);
        (void)ccui::component_has_input(ref, pane);
        (void)ccui::focus_visible(ref, pane);
        (void)ccui::window_focused(ref);
        ccui::scroll_reveal(ref, "list", pane);
        ccui::request_wakeup(ref, 0.5f);
    }

    /* Every component wrapper CUI 1.5 added. */
    ccui::Frame frame(ui);
    {
        ccui::CheckOptions box_opts{};
        auto page = ccui::column(ui, cui_box{});
        (void)page;

        bool revealed = false;
        {
            ccui::VeilOptions veil_opts{};
            veil_opts.label = "Sensitive";
            bool changed = false;
            auto veil = ccui::veil(ui, "veil", revealed, veil_opts, &changed);
            ccui::text(ui, "hidden");
            CHECK(!changed);
        }

        (void)ccui::status_tag(ui, "Failed", CUI_TAG_FAILED);

        float ratio = 0.5f;
        ccui::RatioSliderOptions ratio_opts{};
        ratio_opts.tone = CUI_TONE_INFO;
        (void)ccui::ratio_slider(ui, "COFFEE", "MILK", ratio, &ratio_opts);

        float hue = 190.0f;
        ccui::GradientSliderOptions hue_opts{};
        hue_opts.swatch = true;
        (void)ccui::gradient_slider(ui, "Hue", hue, 0.0f, 360.0f, &hue_opts);

        int steps = 2;
        ccui::StepSliderOptions step_opts{};
        step_opts.tool = CUI_ICON_REFRESH_CW;
        (void)ccui::step_slider(ui, "Variations", steps, 1, 4, &step_opts);

        cui_color palette[3] = {{200, 30, 40, 255}, {30, 200, 40, 255}, {30, 40, 200, 255}};
        bool locked[3] = {false, false, false};
        std::uint32_t seed = 7;
        ccui::PaletteStripOptions palette_opts{};
        palette_opts.seed = &seed;
        (void)ccui::palette_strip(ui, "Palette", palette, locked, 3, &palette_opts);

        int aspect = 1;
        ccui::AspectPickerOptions aspect_opts{};
        aspect_opts.custom = true;
        (void)ccui::aspect_picker(ui, "Aspect ratio", aspect, &aspect_opts);

        static const char* const formats[] = {"png", "jpg", "webp"};
        int format = 0;
        ccui::OptionActionOptions action_opts{};
        action_opts.tooltip = "Download";
        (void)ccui::option_action(ui, "Save as", formats, 3, format, CUI_ICON_DOWNLOAD,
                                  &action_opts);

        std::uint32_t random_seed = 1234567890u;
        bool fixed = false;
        ccui::SeedFieldOptions seed_opts{};
        seed_opts.value = "Random each run";
        (void)ccui::seed_field(ui, "Seed", random_seed, fixed, &seed_opts);
    }

    {
        ccui::ToolbarOptions tools{};
        tools.style = CUI_TOOLBAR_GROUPED;
        auto bar = ccui::toolbar(ui, "tools", &tools);

        {
            auto group = ccui::toolbar_group(ui);
            ccui::ToolOptions undo{};
            undo.tooltip = "Undo";
            (void)ccui::toolbar_button(ui, CUI_ICON_UNDO_2, &undo);
            ccui::toolbar_separator(ui);
            ccui::toolbar_spacer(ui);
        }

        int mode = 0;
        static const char* const modes[] = {CUI_ICON_MOVE, CUI_ICON_TYPE};
        static const char* const mode_names[] = {"Move", "Text"};
        ccui::ToolbarRadioOptions radio_opts{};
        radio_opts.labels = mode_names;
        (void)ccui::toolbar_radio(ui, "mode", modes, 2, mode, &radio_opts);

        ccui::ToolOptions primary{};
        primary.tooltip = "Generate";
        (void)ccui::toolbar_primary(ui, CUI_ICON_SPARKLES, &primary);

        int scale = 0;
        ccui::ToolOptions cycle{};
        cycle.tooltip = "Scale";
        (void)ccui::toolbar_cycle(ui, "scale", {"1x", "2x"}, scale, &cycle);

        ccui::flyout_mark(ui);
    }

    {
        ccui::TextFormat format{};
        format.size = 44.0f;
        (void)ccui::format_bar(ui, "format", format);
    }

    {
        cui_live_user users[2] = {};
        users[0].name = "Paul";
        users[0].tone = CUI_TONE_WARNING;
        users[1].name = "Kate";
        users[1].tone = CUI_TONE_INFO;
        ccui::live_cursors(ui, "cursors", users, 2);
        ccui::presence_pill(ui, "here", users, 2);

        ccui::SelectionRingOptions ring{};
        ring.name = "Paul";
        ccui::selection_ring(ui, ccui::color_of(ref, CUI_COLOR_WARNING), &ring);

        ccui::NodeView view = {0.0f, 0.0f, 1.0f};
        cui_canvas_toggle toggle = {CUI_ICON_EYE, "Grid", nullptr};
        ccui::CanvasControlsOptions rails{};
        rails.toggles = &toggle;
        rails.toggle_count = 1;
        (void)ccui::canvas_controls(ui, "zoom", view, &rails);
    }

    {
        unsigned char pixels[8 * 8 * 4];
        std::memset(pixels, 0x40, sizeof pixels);
        ccui::Texture picture(ui, 8, 8, pixels);
        CHECK(picture);
        std::memset(pixels, 0x80, sizeof pixels);
        picture.update(0, 0, 8, 8, pixels);
        picture.update(2, 2, 4, 4, pixels, 8 * 4);

        ccui::ResultCardOptions card{};
        card.caption = "Soft gradients";
        card.badge = "Done";
        (void)ccui::result_card(ui, "result", picture.get(), "Final result", &card);
    }

    {
        static const ccui::SelectionAction actions[] = {
            {CUI_ICON_MOVE, "Move", CUI_TONE_NEUTRAL},
            {CUI_ICON_TRASH_2, "Delete", CUI_TONE_DANGER}};
        bool picked[3] = {true, false, true};
        ccui::SelectionBarOptions bar{};
        bar.selected = picked;
        bar.item_count = 3;
        (void)ccui::selection_bar(ui, "bulk", 0, actions, 2, &bar);
    }

    {
        float waves[16];
        for (int k = 0; k < 16; ++k) waves[k] = 0.2f + 0.05f * static_cast<float>(k);
        float resampled[4] = {};
        CHECK(ccui::voice_resample(waves, 16, resampled, 4) == 4);

        ccui::VoiceWaveOptions wave_opts{};
        (void)ccui::voice_wave(ui, "wave", waves, 16, &wave_opts);

        float progress = 0.25f;
        ccui::VoiceWaveOptions clip_opts{};
        clip_opts.progress = &progress;
        (void)ccui::voice_wave(ui, "clip", waves, 16, &clip_opts);

        ccui::VoiceNote note{};
        note.levels = waves;
        note.count = 16;
        note.duration = 4.0f;
        note.speed = 1.0f;
        ccui::VoiceNoteOptions note_opts{};
        note_opts.mine = true;
        (void)ccui::voice_note(ui, "note", note, &note_opts);

        std::uint8_t owners[16] = {};
        bool muted = false;
        ccui::VoiceSessionOptions session{};
        session.owners = owners;
        session.transcript = "Clear and cool";
        session.upcoming = " tomorrow";
        session.speaker = CUI_VOICE_YOU;
        session.muted = &muted;
        (void)ccui::voice_session(ui, "call", CUI_VOICE_LISTENING, waves, 16, &session);
    }

    /* Every wrapper above built something; the draw data is readable once the
     * frame has ended. */
    frame.end();
    CHECK(ccui::draw_data(ui).command_count() > 0);

    /* The tree table guard, the drop relinking and the context menu. */
    {
        ccui::Frame tree_frame(ui);
        ccui::TreeNode nodes[3] = {};
        nodes[0] = cui_tree_node{-1, 1, -1, CUI_TREE_HAS_CHILDREN | CUI_TREE_OPEN};
        nodes[1] = cui_tree_node{0, -1, 2, 0};
        nodes[2] = cui_tree_node{0, -1, -1, 0};
        int root = 0;
        int cursor = -1;
        static const cui_grid_column columns[1] = {
            {"Name", 200.0f, CUI_TEXT_LEFT, false, false, 0}};

        ccui::TreeTableOptions opts{};
        opts.root = root;
        opts.cursor = &cursor;
        opts.draggable = true;
        opts.height = CUI_PX(120);
        {
            auto table = ccui::tree_table(ui, "tree", columns, 1, nodes, 3, &opts);
            for (int n; (n = ccui::tree_table_row(ui)) >= 0;) {
                ccui::tree_table_name(ui, n == 0 ? "src" : n == 1 ? "core.c" : "main.c",
                                      n == 0 ? CUI_ICON_FOLDER : CUI_ICON_FILE);
                CHECK(ccui::tree_table_depth(ui) >= 0);
            }
            const ccui::TreeTableEvents events = table.end();
            CHECK(events.drop_count == 0);
        }

        int menu_node = -1;
        {
            auto menu = ccui::tree_table_menu(ui, "tree", menu_node);
            CHECK(!menu);
        }

        int moved = 2;
        root = ccui::tree_move(nodes, 3, root, &moved, 1, 1, CUI_TREE_DROP_BEFORE);
        CHECK(nodes[2].parent == 0);
        CHECK(nodes[0].first_child == 2);
        CHECK(nodes[2].next_sibling == 1);
        (void)root;

        ccui::tree_sort(nodes, 3, 0,
                        [](void*, int a, int b) { return a < b ? -1 : a > b ? 1 : 0; });
    }

    /* The canvas with input options, and the wheel helpers. The result reports
     * the previous frame's layout, so it takes two frames to have a rectangle. */
    {
        const auto paint = [](cui_ctx* ctx, cui_rect rect, void*) {
            ccui::wheel_region(ccui::ContextRef(ctx), static_cast<cui_id>(0x51u), rect);
        };
        ccui::CanvasOptions canvas_opts{};
        canvas_opts.focusable = true;
        {
            ccui::Frame first(ui);
            (void)ccui::canvas(ui, "canvas", CUI_PX(60), CUI_PX(40), paint, nullptr, 0,
                               canvas_opts);
        }
        ccui::Frame second(ui);
        const auto result = ccui::canvas(ui, "canvas", CUI_PX(60), CUI_PX(40), paint, nullptr, 0,
                                         canvas_opts);
        CHECK(result.rect.w > 0.0f);

        cui_vec2 delta{};
        (void)ccui::wheel_take(ui, static_cast<cui_id>(0x51u), delta);
    }
}

/* Builds every wrapper CUI 1.6 added and checks the observable frame helpers
 * and the board, title bar and table guards. */
void test_cui_16_wrappers() {
    ccui::SwRenderer sw;
    sw.set_threads(1);
    cui_ctx_desc desc{};
    desc.renderer = sw.iface();
    auto maybe = ccui::Context::try_create(desc);
    CHECK(maybe.has_value());
    if (!maybe) return;
    ccui::Context ui = std::move(*maybe);
    ccui::ContextRef ref = ui.ref();
    cui_set_viewport(ui.get(), 520.0f, 900.0f, 1.0f);

    {
        ccui::Frame frame(ui);

        CHECK(!ccui::is_click_on_press(ref));
        ccui::set_click_on_press(ref, true);
        CHECK(ccui::is_click_on_press(ref));
        {
            auto scope = ccui::click_on_press_scope(ref, false);
            CHECK(!ccui::is_click_on_press(ref));
        }
        CHECK(ccui::is_click_on_press(ref));
        ccui::set_click_on_press(ref, false);
        CHECK(!ccui::is_click_on_press(ref));

        ccui::focus_id(ref, ccui::make_id(ref, "search"));
        ccui::focus_id(ref, 0);
        (void)ccui::font_add_system_fallback(ref);
        CHECK(ccui::title_bar_hit_test(ref, 10.0f, 10.0f) == CUI_TITLE_BAR_NONE);

        const char* const query = ccui::command_palette_query(ref);
        CHECK(query != nullptr && query[0] == '\0');

        static ccui::WindowFrame frame_state{};
        static ccui::WindowButton window_button = CUI_WINDOW_BUTTON_CLOSE;
        CHECK(!frame_state.maximized && !frame_state.resizable);
        CHECK(window_button == CUI_WINDOW_BUTTON_CLOSE);
        static_assert(static_cast<int>(CUI_BOARD_CAP_DOT) > 0, "board cap enum");
        static_assert(sizeof(ccui::ScrollBlit) > 0, "scroll blit type");
    }

    ccui::Frame frame(ui);
    {
        ccui::TabsOptions tabs_opts{};
        static const char* const badges[] = {"3", "", "12"};
        tabs_opts.badges = badges;
        tabs_opts.size = CUI_SIZE_SM;
        int tab = 0;
        (void)ccui::tabs(ref, "badged", {"All", "Mine", "Shared"}, tab, &tabs_opts);

        ccui::MetricOptions metric{};
        metric.color = CUI_COLOR_DANGER;
        ccui::metric(ref, "Open incidents", "4", &metric);
    }

    {
        ccui::TableColumn columns[2] = {};
        columns[0].title = "Name";
        columns[0].descending_first = true;
        columns[1].title = "Count";
        columns[1].width = CUI_PX(80);
        ccui::TableOptions opts{};
        opts.plain = true;
        opts.height = CUI_PX(140);
        {
            auto table = ccui::table(ref, "table", columns, 2, &opts);
            CHECK(table.active());
            if (table) {
                bool open = true;
                ccui::TableGroupRowOptions group{};
                group.disabled = false;
                (void)ccui::table_group_row(ref, open, &group);
                (void)ccui::table_row(ref, false);
                ccui::table_reveal_row(ref, 0);
                ccui::table_cell(ref);
                ccui::table_cell_text(ref, "Alpha");
                ccui::table_cell(ref);
                ccui::table_cell_text(ref, "1");
            }
        }
    }

    {
        ccui::JsonOptions opts{};
        opts.max_nodes = 16;
        opts.plain = true;
        (void)ccui::json_view(ref, "json", R"({"items":[{"name":"Alpha"}]})", &opts);
        (void)ccui::json_view_selected_path(ref, "json");
        (void)ccui::json_view_selected_value(ref, "json");
    }

    {
        ccui::TitleBarOptions opts{};
        opts.icon = CUI_ICON_NOTEBOOK_PEN;
        opts.title = "Workspace";
        opts.no_border = true;
        {
            auto bar = ccui::title_bar(ref, "title", &opts);
            CHECK(bar.active());
            ccui::text(ref, "Title bar");
        }
    }

    {
        ccui::NodeView view = {0.0f, 0.0f, 1.0f};
        cui_rect alpha = {16.0f, 16.0f, 140.0f, 0.0f};
        cui_rect beta = {190.0f, 80.0f, 140.0f, 0.0f};
        char label[16] = "edited";
        ccui::BoardOptions opts{};
        opts.height = CUI_PX(220);
        opts.minimap = true;
        opts.snap = 8.0f;
        opts.drag_selects = true;
        opts.read_only = true;
        {
            auto board = ccui::board(ref, "board-test", view, &opts);
            CHECK(board.active());
            if (board) {
                int id = -1;
                float x = 0.0f, y = 0.0f;
                int from = 0, to = 0;
                while (ccui::board_item_deleted(ref, id)) {}
                while (ccui::board_link_removed(ref, id)) {}
                while (ccui::board_label_changed(ref, id)) {}
                while (ccui::board_link_created(ref, from, to)) {}
                while (ccui::board_link_dropped(ref, from, x, y)) {}
                while (ccui::board_activated(ref, id, x, y)) {}

                ccui::BoardItemOptions item{};
                item.tone = CUI_TONE_INFO;
                {
                    auto first = ccui::board_item(ref, 1, alpha, &item);
                    if (first) ccui::text(ref, "Alpha");
                }
                item.tone = CUI_TONE_TEAL;
                item.radius = -1.0f;
                {
                    auto second = ccui::board_item(ref, 2, beta, &item);
                    if (second) ccui::text(ref, "Beta");
                }
                (void)ccui::board_selected(ref, 1);

                ccui::BoardLinkOptions link{};
                link.path = CUI_BOARD_ELBOW;
                link.dash = CUI_BOARD_DOTTED;
                link.start_cap = CUI_BOARD_CAP_DOT;
                link.end_cap = CUI_BOARD_CAP_ARROW;
                link.label_edit = label;
                link.label_cap = sizeof label;
                link.width = 2.0f;
                (void)ccui::board_link(ref, 10, 1, 2, &link);
            }
        }
        ccui::BoardTarget target{};
        {
            auto menu = ccui::board_menu(ref, "board-test", target);
            CHECK(!menu);
        }
    }

    {
        ccui::MetricOptions metric{};
        metric.color = CUI_COLOR_DANGER;
        ccui::metric(ref, "Warnings", "2", &metric);

        ccui::JsonOptions json{};
        json.max_nodes = 8;
        json.plain = true;
        (void)ccui::json_view(ref, "json-plain", "{}", &json);

        ccui::GanttOptions gantt{};
        gantt.plain = true;
        ccui::GanttTask tasks[1] = {};
        tasks[0].name = "Task";
        tasks[0].start = 0;
        tasks[0].end = 2;
        (void)ccui::gantt(ref, "gantt-plain", tasks, 1, ccui::date_today(), 4, &gantt);

        ccui::WeekOptions week{};
        week.plain = true;
        (void)ccui::week_calendar(ref, "week-plain", ccui::date_today(), nullptr, 0, &week);

        ccui::CoverageOptions coverage{};
        coverage.plain = true;
        coverage.height = 80.0f;
        static const ccui::CoverageFile file = {"core.c", 20, 16, 0, 0, 3, 2};
        (void)ccui::coverage(ref, "coverage-plain", &file, 1, &coverage);

        ccui::GraphOptions graph{};
        graph.plain = true;
        graph.height = 100.0f;
        static const ccui::GraphNode nodes[2] = {{"A", nullptr, CUI_TONE_NEUTRAL},
                                                {"B", nullptr, CUI_TONE_NEUTRAL}};
        ccui::GraphEdge edge{};
        edge.from = 0;
        edge.to = 1;
        edge.weight = 2.0f;
        edge.label = "uses";
        edge.style = CUI_GRAPH_EDGE_DASHED;
        edge.tone = CUI_TONE_INFO;
        (void)ccui::graph_view(ref, "graph-plain", nodes, 2, &edge, 1, &graph);
    }

    frame.end();
    const ccui::DrawDataView data = ccui::draw_data(ref);
    CHECK(data);
    CHECK(data.scroll_blit_count() >= 0);
    (void)data.scroll_blits();

    {
        const ccui::Texture empty = ccui::Texture::load_memory(ref, "not an image", 12);
        CHECK(!empty);
        const ccui::Texture no_data = ccui::Texture::load_memory(ref, nullptr, 0);
        CHECK(!no_data);
    }
}

#ifdef CCUI_TEST_APP
void test_app_compile_only() {    cui_app_desc desc{};
    desc.hidden = true;
    desc.continuous = true;
    desc.renderer = CUI_RENDERER_SOFTWARE;
    desc.custom_title_bar = true;
    desc.load_system_cjk = true;
    desc.fullscreen = true;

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

    if (false) {
        const int with_backdrop = ccui::run_with_backdrop(desc, CUI_BACKDROP_WINDOW, 191, frame);
        (void)with_backdrop;

        ccui::App app(desc, CUI_BACKDROP_WINDOW, 191);
        auto maybe = ccui::App::try_create(desc, CUI_BACKDROP_SIDEBAR, 191);
        if (maybe) {
            ccui::App& window = *maybe;
            window.wake();
            window.set_live_frame([](cui_ctx*, void*) {});
            window.set_live_frame(nullptr);
            window.set_intercept_close(true);
            (void)window.close_requested();
            (void)window.set_custom_title_bar(false);
            (void)window.custom_title_bar();
            (void)window.set_backdrop(CUI_BACKDROP_POPOVER);
            (void)window.backdrop();
            window.set_backdrop_opacity(200);
            (void)window.backdrop_opacity();
            window.fullscreen();
            (void)window.window_state();
            window.set_sw_threads(1);
            (void)window.native_display();
        }
        app.fullscreen();
        app.set_backdrop(CUI_BACKDROP_BLUR_ALWAYS);
        app.set_backdrop_opacity(255);
        app.wake();
        app.set_live_frame(nullptr);
        app.set_intercept_close(true);
        (void)app.close_requested();
        (void)app.set_custom_title_bar(true);
        (void)app.custom_title_bar();
        (void)app.backdrop();
        (void)app.backdrop_opacity();
        (void)app.native_display();
        (void)app.set_sw_threads(1);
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
    test_dither_parity();
    test_board_parity();
    test_cui_15_wrappers();
    test_cui_16_wrappers();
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
