/* Caffeine: how much is still in you at bedtime. Drag a cup along the time axis,
 * click the chart to add one, double-click a cup to remove it, and the curve,
 * the peak and the verdict follow. It shows the instrument components together:
 * a dot-matrix chart with annotations, an event track under it, readouts and a
 * dot-matrix display.
 *
 * This is the CCUI port of CUI/examples/caffeine.c. */
#include <ccui/app.hpp>
#include <ccui/components.hpp>

#include <cmath>
#include <cstdio>

namespace {

constexpr int kMaxCups = 12;
constexpr int kSamples = 145;         /* every 10 minutes from 06:00 to 06:00 */
constexpr double kDayStart = 6.0;
constexpr double kDayEnd = 30.0;
constexpr double kBedtime = 23.0;
constexpr float kLimitMg = 50.0f;     /* what still lets you fall asleep, for this example */
constexpr double kCupMg = 95.0;
constexpr double kHalfLife = 5.0;     /* hours */

struct AppState {
    double cups[kMaxCups] = {8.0, 10.75, 12.25};   /* hours since midnight, sorted by the event track */
    int count = 3;
    int selected = 2;
    float curve[kMaxCups][kSamples] = {};          /* each cup's share, one series per cup */
};

/* one cup's caffeine at `t` hours after drinking it: absorbed over about 45
 * minutes, then cleared with a half-life of five hours */
double cup_level(double t) {
    if (t <= 0) return 0.0;
    const double ke = std::log(2.0) / kHalfLife;
    const double ka = std::log(2.0) / 0.25;
    return kCupMg * ka / (ka - ke) * (std::exp(-ke * t) - std::exp(-ka * t));
}

double level_at(const double* cups, int n, double at) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) sum += cup_level(at - cups[i]);
    return sum;
}

const char* clock_text(char* buf, std::size_t cap, double h) {
    const int minutes = static_cast<int>(std::lround(h * 60.0)) % (24 * 60);
    std::snprintf(buf, cap, "%02d:%02d", minutes / 60, minutes % 60);
    return buf;
}

void frame(ccui::ContextRef ui, AppState& a) {
    char t1[16], t2[16], line1[64], line2[64], verdict[64];

    /* the model: every cup's curve, the total's peak and what is left at bedtime */
    double peak = 0.0, peak_at = kDayStart;
    for (int s = 0; s < kSamples; ++s) {
        const double at = kDayStart + (kDayEnd - kDayStart) * s / (kSamples - 1);
        double total = 0.0;
        for (int c = 0; c < a.count; ++c) {
            a.curve[c][s] = static_cast<float>(cup_level(at - a.cups[c]));
            total += a.curve[c][s];
        }
        if (total > peak) {
            peak = total;
            peak_at = at;
        }
    }
    const double at_bed = level_at(a.cups, a.count, kBedtime);

    /* the verdict: the latest time the last cup could be drunk and still be under the line */
    if (a.count == 0) {
        std::snprintf(verdict, sizeof verdict, "NO CUPS YET");
    } else if (level_at(a.cups, a.count - 1, kBedtime) > kLimitMg) {
        std::snprintf(verdict, sizeof verdict, "OVER THE LINE EVEN WITHOUT THE LAST CUP");
    } else {
        double lo = kDayStart, hi = kBedtime;
        for (int k = 0; k < 40; ++k) {
            const double mid = (lo + hi) / 2;
            double cups[kMaxCups];
            for (int c = 0; c < a.count - 1; ++c) cups[c] = a.cups[c];
            cups[a.count - 1] = mid;
            if (level_at(cups, a.count, kBedtime) <= kLimitMg)
                lo = mid;
            else
                hi = mid;
        }
        std::snprintf(verdict, sizeof verdict, "LAST CUP BY %s",
                      clock_text(t1, sizeof t1, std::floor(lo * 4) / 4));
    }

    cui_box page{};
    page.width = CUI_FILL;
    page.height = CUI_FILL;
    page.bg = CUI_COLOR_BACKGROUND;
    page.align = CUI_ALIGN_CENTER;
    {
        auto page_scope = ccui::column(ui, page);

        cui_box inner{};
        inner.width = CUI_FILL;
        inner.max_width = 880;
        inner.height = CUI_FILL;
        inner.pad = 28;
        inner.gap = 22;
        {
            auto inner_scope = ccui::column(ui, inner);

            cui_box header{};
            header.width = CUI_FILL;
            header.gap = 28;
            header.wrap = true;
            header.align = CUI_ALIGN_END;
            {
                auto header_scope = ccui::row(ui, header);

                cui_box title{};
                title.gap = 4;
                {
                    auto title_scope = ccui::column(ui, title);
                    char sub[64];
                    std::snprintf(sub, sizeof sub, "%d CUPS \xc2\xb7 %.0f MG \xc2\xb7 HALF-LIFE %.0fH",
                                  a.count, a.count * kCupMg, kHalfLife);
                    ccui::TextOptions mono{};
                    mono.font = CUI_FONT_MONO;
                    ccui::text(ui, "CAFFEINE", &mono);

                    ccui::TextOptions mono_small{};
                    mono_small.font = CUI_FONT_MONO;
                    mono_small.color = CUI_COLOR_TEXT_MUTED;
                    mono_small.size = 12;
                    ccui::text(ui, sub, &mono_small);
                }

                ccui::spacer(ui);

                if (a.count) std::snprintf(line1, sizeof line1, "%.0f", peak);
                ccui::ReadoutOptions peak_opts{};
                peak_opts.unit = "MG";
                peak_opts.detail = a.count ? clock_text(t2, sizeof t2, peak_at) : "";
                peak_opts.size = CUI_SIZE_SM;
                ccui::readout(ui, "PEAK", a.count ? line1 : "\xe2\x80\x94", &peak_opts);

                std::snprintf(line2, sizeof line2, "%.0f", at_bed);
                ccui::ReadoutOptions bed_opts{};
                bed_opts.unit = "MG";
                bed_opts.size = CUI_SIZE_SM;
                bed_opts.accent = at_bed > kLimitMg;
                bed_opts.detail = at_bed > kLimitMg ? "OVER THE LINE" : "UNDER THE LINE";
                ccui::readout(ui, "AT BED", line2, &bed_opts);
            }

            /* the chart: one series per cup, the selected one in the accent color */
            ccui::DotSeries series[kMaxCups];
            for (int c = 0; c < a.count; ++c)
                series[c] = ccui::DotSeries{a.curve[c], nullptr, c == a.selected};

            std::snprintf(line1, sizeof line1, "PEAK %.0f MG", peak);
            std::snprintf(line2, sizeof line2, "%.0f MG STILL IN YOU", at_bed);
            const ccui::ChartAnnotation notes[3] = {
                {CUI_ANNOTATION_Y, 0.0, kLimitMg, "50", nullptr, false},
                {CUI_ANNOTATION_X, kBedtime, 0.0, "BED 23:00", line2, false},
                {CUI_ANNOTATION_X, peak_at, 0.0, line1, clock_text(t2, sizeof t2, peak_at), false},
            };

            cui_box plot{};
            plot.width = CUI_FILL;
            plot.gap = 0;
            {
                auto plot_scope = ccui::column(ui, plot);

                ccui::DotChartOptions chart{};
                chart.height = 300.0f;
                chart.x_min = kDayStart;
                chart.x_max = kDayEnd;
                chart.x_units = CUI_AXIS_HOURS;
                chart.min = 0.0f;
                chart.max = 260.0f;
                chart.unit = "MG";
                chart.no_axis = true;
                chart.annotations = notes;
                chart.annotation_count = a.count ? 3 : 1;
                const ccui::DotChartResult r =
                    ccui::dot_chart(ui, "level", series, a.count, kSamples, &chart);

                /* a click on the chart pours a cup there */
                if (r.clicked && a.count < kMaxCups) {
                    const double at = std::floor(r.x * 4 + 0.5) / 4;
                    a.cups[a.count++] = at;
                    for (int i = a.count - 1; i > 0 && a.cups[i] < a.cups[i - 1]; --i) {
                        const double t = a.cups[i];
                        a.cups[i] = a.cups[i - 1];
                        a.cups[i - 1] = t;
                        a.selected = i - 1;
                    }
                    if (a.selected < 0 || a.cups[a.selected] != at) a.selected = a.count - 1;
                }

                ccui::EventTrackOptions track{};
                track.step = 0.25;
                track.units = CUI_AXIS_HOURS;
                track.label_step = 6;
                track.selected = &a.selected;
                ccui::event_track(ui, "cups", a.cups, a.count, kMaxCups, kDayStart, kDayEnd, &track);
            }

            ccui::spacer(ui);

            ccui::DotDisplayOptions display{};
            display.pitch = 3;
            display.width = CUI_FILL;
            display.accent = a.count && verdict[0] == 'O';
            ccui::dot_display(ui, verdict, &display);
        }
    }
}

} // namespace

int main() {
    AppState state;

    cui_app_desc desc{};
    desc.title = "Caffeine";
    desc.width = 900;
    desc.height = 700;
    desc.theme = CUI_THEME_DARK;
    desc.accent = CUI_ACCENT_BLUE;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
