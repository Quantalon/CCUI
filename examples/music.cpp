/* The CCUI port of CUI/examples/music.c: a music player with generated cover
 * art, a track list, a "made for you" grid and a transport bar. Shows custom
 * painting mixed with stock components. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cmath>
#include <cstddef>
#include <cstdio>

namespace {

struct Track {
    const char* title;
    const char* artist;
    const char* album;
    int seconds;
    int art;
};

const Track kTracks[] = {
    {"Low Tide", "Marlow Avenue", "Night Shift", 222, 0},
    {"Static Bloom", "Velvet Circuit", "Soft Machines", 247, 1},
    {"Low Orbit", "Kaito Mori", "Satellites", 198, 2},
    {"Paper Lanterns", "The Quiet Hours", "Ember", 263, 3},
    {"Glass Harbor", "Ilse Varga", "Tidal", 231, 4},
    {"After Hours", "Hollis & Grey", "Night Shift", 214, 0},
    {"Signal / Noise", "Pale Static", "Frequencies", 276, 5},
};

constexpr int kTrackCount = static_cast<int>(sizeof kTracks / sizeof kTracks[0]);

/* Cover art: flat shapes in a few printed colors, like a screen printed
 * sleeve. Each index picks a palette and a composition. */
struct Palette {
    unsigned bg;
    unsigned a;
    unsigned b;
};

const Palette kPalettes[] = {
    {0xc8553d, 0xf2e8cf, 0x2d3047},   /* terracotta, cream, ink */
    {0x2d3047, 0xe0a458, 0xf2e8cf},   /* ink, ochre, cream */
    {0x5b8e7d, 0xf2e8cf, 0x2d3047},   /* sage */
    {0xe0a458, 0x2d3047, 0xc8553d},   /* ochre */
    {0x1f3a5f, 0x8fb8de, 0xf2e8cf},   /* navy, sky */
    {0xf2e8cf, 0xc8553d, 0x2d3047},   /* cream */
};

struct ArtPaint {
    int art;
    float radius;
    bool icon;
};

void paint_art(cui_ctx* ui, cui_rect r, void* user) {
    auto* a = static_cast<ArtPaint*>(user);
    const Palette& p = kPalettes[a->art % 6];
    const cui_color bg = CUI_RGB(p.bg);
    const cui_color ca = CUI_RGB(p.a);
    const cui_color cb = CUI_RGB(p.b);
    const float s = r.w;
    cui_draw_rect(ui, r, CUI_CORNERS(a->radius), bg);
    {
        auto clip = ccui::clip(ui, r);
        switch (a->art % 6) {
        case 0:   /* a low sun and a small moon */
            cui_draw_circle(ui, cui_vec2{r.x + s * 0.62f, r.y + s * 0.70f}, s * 0.36f, ca);
            cui_draw_circle(ui, cui_vec2{r.x + s * 0.24f, r.y + s * 0.26f}, s * 0.09f, cb);
            break;
        case 1:   /* three bands */
            for (int k = 0; k < 3; ++k)
                cui_draw_rect(ui,
                              cui_rect{r.x, r.y + s * (0.22f + static_cast<float>(k) * 0.2f), s,
                                       s * 0.09f},
                              CUI_CORNERS(0), k == 1 ? cb : ca);
            break;
        case 2:   /* a quarter disc in the corner, a bar across */
            cui_draw_circle(ui, cui_vec2{r.x, r.y + s}, s * 0.62f, ca);
            cui_draw_rect(ui, cui_rect{r.x + s * 0.5f, r.y + s * 0.18f, s * 0.34f, s * 0.08f},
                          CUI_CORNERS(0), cb);
            break;
        case 3:   /* rings */
            for (int k = 3; k >= 1; --k)
                cui_draw_arc(ui, cui_vec2{r.x + s * 0.5f, r.y + s * 0.5f},
                             s * 0.12f * static_cast<float>(k), 0.0f, 6.2831853f, s * 0.035f,
                             k == 2 ? cb : ca);
            break;
        case 4:   /* a grid of dots, one out of place */
            for (int y = 0; y < 4; ++y)
                for (int x = 0; x < 4; ++x)
                    cui_draw_circle(ui,
                                    cui_vec2{r.x + s * (0.2f + static_cast<float>(x) * 0.2f),
                                             r.y + s * (0.2f + static_cast<float>(y) * 0.2f)},
                                    s * 0.045f, (x == 2 && y == 1) ? cb : ca);
            break;
        default:  /* half a disc on a line */
            cui_draw_circle(ui, cui_vec2{r.x + s * 0.5f, r.y + s * 0.58f}, s * 0.3f, ca);
            cui_draw_rect(ui, cui_rect{r.x, r.y + s * 0.58f, s, s * 0.42f}, CUI_CORNERS(0), bg);
            cui_draw_rect(ui, cui_rect{r.x + s * 0.1f, r.y + s * 0.58f, s * 0.8f, s * 0.025f},
                          CUI_CORNERS(0), cb);
            break;
        }
    }   /* clip */
    if (a->icon) cui_draw_icon(ui, CUI_ICON_MUSIC, r, s * 0.3f, cui_alpha(cb, 0.9f));
}

void cover(ccui::ContextRef ui, const char* id, int art, float size, float radius) {
    ArtPaint a{};
    a.art = art;
    a.radius = radius;
    a.icon = false;
    cui_canvas(ui.get(), id, CUI_PX(size), CUI_PX(size), paint_art, &a, sizeof a);
}

/* Equalizer bars for the playing row. */
struct EqPaint {
    float t;
};

void paint_eq(cui_ctx* ui, cui_rect r, void* user) {
    auto* e = static_cast<EqPaint*>(user);
    for (int i = 0; i < 3; ++i) {
        const float h =
            4.0f + 8.0f * (0.5f + 0.5f * std::sin(e->t * 6.0f + static_cast<float>(i) * 1.9f));
        cui_draw_rect(ui,
                      cui_rect{r.x + 2.0f + static_cast<float>(i) * 4.5f, r.y + r.h - 2.0f - h, 3.0f,
                               h},
                      CUI_CORNERS(1), CUI_COLOR_ACCENT);
    }
}

struct RowBg {
    bool hovered;
    bool selected;
};

void paint_row(cui_ctx* ui, cui_rect r, void* user) {
    auto* b = static_cast<RowBg*>(user);
    if (b->selected)
        cui_draw_rect(ui, r, CUI_CORNERS(10), cui_token_color(ui, CUI_TOKEN_ACTIVE));
    else if (b->hovered)
        cui_draw_rect(ui, r, CUI_CORNERS(10), cui_token_color(ui, CUI_TOKEN_HOVER));
}

bool row_background(ccui::ContextRef ui, bool selected) {
    bool& hover = ccui::state<bool>(ui, ccui::make_id(ui, "bg"));
    RowBg b{};
    b.hovered = hover;
    b.selected = selected;
    cui_canvas_result res =
        cui_canvas(ui.get(), "bg", CUI_FILL, CUI_FILL, paint_row, &b, sizeof b);
    hover = res.hovered;
    return res.clicked;
}

struct AppState {
    int nav = 0;
    int playing = 0;
    int playlist = 0;
    bool paused = false;
    bool shuffle = false;
    bool liked[kTrackCount] = {};
    float position = 0.0f;
    float volume = 0.0f;
    double time = 0.0;
    char search[64] = {};
    bool drawer = false;   /* the library drawer on a narrow window */
};

bool compact(ccui::ContextRef ui) { return ccui::viewport_size(ui).x < 820.0f; }

void fmt_time(char* out, std::size_t cap, int seconds) {
    std::snprintf(out, cap, "%d:%02d", seconds / 60, seconds % 60);
}

void library(ccui::ContextRef ui, AppState& s);

void sidebar(ccui::ContextRef ui, AppState& s) {
    cui_box sidebar_opts{};
    sidebar_opts.width = CUI_PX(248.0f);
    sidebar_opts.height = CUI_FILL;
    sidebar_opts.bg = CUI_COLOR_SURFACE_MUTED;
    sidebar_opts.pad = 12.0f;
    sidebar_opts.gap = 2.0f;
    {
        auto sidebar_scope = ccui::column(ui, sidebar_opts);

        cui_box header_opts{};
        header_opts.gap = 10.0f;
        header_opts.pad_x = 6.0f;
        header_opts.pad_top = 4.0f;
        header_opts.pad_bottom = 14.0f;
        header_opts.align = CUI_ALIGN_CENTER;
        {
            auto header_scope = ccui::row(ui, header_opts);

            cui_box logo_opts{};
            logo_opts.width = CUI_PX(26.0f);
            logo_opts.height = CUI_PX(26.0f);
            logo_opts.radius = 13.0f;
            logo_opts.bg = CUI_COLOR_ACCENT;
            logo_opts.dir = CUI_STACK;
            logo_opts.align = CUI_ALIGN_CENTER;
            logo_opts.justify = CUI_JUSTIFY_CENTER;
            {
                auto logo_scope = ccui::box(ui, logo_opts);
                ccui::icon(ui, CUI_ICON_AUDIO_LINES, 14.0f, CUI_COLOR_ACCENT_FOREGROUND);
            }

            ccui::TextOptions brand{};
            brand.font = CUI_FONT_MEDIUM;
            brand.size = 15.0f;
            ccui::text(ui, "Tempo", &brand);
        }

        library(ui, s);
    }
}

/* navigation and playlists: in the sidebar, or in a drawer on a narrow window */
void library(ccui::ContextRef ui, AppState& s) {
    {
        static const char* items[] = {"Home", "Browse", "Radio"};
        static const char* icons[] = {CUI_ICON_HOUSE, CUI_ICON_COMPASS, CUI_ICON_RADIO};
        for (int i = 0; i < 3; ++i) {
            ccui::NavOptions item{};
            item.icon = icons[i];
            item.selected = s.nav == i;
            item.group = "nav";
            if (ccui::nav_item(ui, items[i], &item)) {
                s.nav = i;
                s.drawer = false;
            }
        }

        cui_box spacer_opts{};
        spacer_opts.height = CUI_PX(14.0f);
        {
            auto spacer_scope = ccui::box(ui, spacer_opts);
        }

        cui_box section_opts{};
        section_opts.pad_right = 4.0f;
        section_opts.align = CUI_ALIGN_CENTER;
        {
            auto section_scope = ccui::row(ui, section_opts);

            cui_box section_label_opts{};
            section_label_opts.width = CUI_FILL;
            {
                auto section_label_scope = ccui::box(ui, section_label_opts);
                ccui::nav_section(ui, "Your library");
            }

            ccui::ButtonOptions new_playlist{};
            new_playlist.size = CUI_SIZE_SM;
            new_playlist.tooltip = "New playlist";
            ccui::icon_button(ui, CUI_ICON_PLUS, &new_playlist);
        }

        static const char* lists[] = {"Late Night Coding", "Deep Focus", "Long Drive",
                                      "Morning Coffee", "Rainy Afternoons"};
        static const char* counts[] = {"48 songs", "112 songs", "64 songs", "37 songs",
                                       "29 songs"};
        auto library_id = ccui::id_scope(ui, "library");
        for (int i = 0; i < 5; ++i) {
            auto item_id = ccui::id_scope(ui, i);
            cui_box item_opts{};
            item_opts.dir = CUI_STACK;
            item_opts.width = CUI_FILL;
            item_opts.height = CUI_PX(52.0f);
            {
                auto item_scope = ccui::box(ui, item_opts);

                if (row_background(ui, s.playlist == i)) {
                    s.playlist = i;
                    s.drawer = false;
                }

                cui_box row_opts{};
                row_opts.width = CUI_FILL;
                row_opts.height = CUI_FILL;
                row_opts.pad_x = 8.0f;
                row_opts.gap = 12.0f;
                row_opts.align = CUI_ALIGN_CENTER;
                {
                    auto row_scope = ccui::row(ui, row_opts);

                    cover(ui, "art", i == 4 ? 5 : i, 38.0f, 8.0f);

                    cui_box labels_opts{};
                    labels_opts.gap = 0.0f;
                    labels_opts.width = CUI_FILL;
                    {
                        auto labels_scope = ccui::column(ui, labels_opts);

                        ccui::TextOptions list_title{};
                        list_title.font = CUI_FONT_MEDIUM;
                        list_title.size = 13.0f;
                        list_title.nowrap = true;
                        ccui::text(ui, lists[i], &list_title);

                        ccui::TextOptions list_count{};
                        list_count.size = 12.0f;
                        list_count.color = CUI_COLOR_TEXT_MUTED;
                        list_count.nowrap = true;
                        ccui::text(ui, counts[i], &list_count);
                    }
                }
            }
        }
    }
}

void hero(ccui::ContextRef ui, AppState& s) {
    const bool narrow = compact(ui);

    cui_box hero_row_opts{};
    hero_row_opts.width = CUI_FILL;
    hero_row_opts.gap = narrow ? 20.0f : 28.0f;
    hero_row_opts.align = CUI_ALIGN_END;
    hero_row_opts.wrap = true;
    {
        auto hero_row_scope = ccui::row(ui, hero_row_opts);

        ArtPaint a{};
        a.art = 0;
        a.radius = 16.0f;
        a.icon = false;
        const float art = narrow ? 148.0f : 196.0f;
        cui_canvas(ui.get(), "hero-art", CUI_PX(art), CUI_PX(art), paint_art, &a, sizeof a);

        cui_box hero_column_opts{};
        hero_column_opts.gap = 10.0f;
        hero_column_opts.width = CUI_FILL;
        hero_column_opts.min_width = 260.0f;
        {
            auto hero_column_scope = ccui::column(ui, hero_column_opts);

            ccui::TextOptions hero_title{};
            hero_title.font = CUI_FONT_DISPLAY;
            hero_title.size = narrow ? 32.0f : 44.0f;
            hero_title.line_height = 1.1f;
            ccui::text(ui, "Late Night Coding", &hero_title);

            ccui::TextOptions hero_desc{};
            hero_desc.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui,
                       "Warm synths and steady beats for the hours after everyone has logged off.",
                       &hero_desc);

            cui_box meta_opts{};
            meta_opts.gap = 8.0f;
            meta_opts.align = CUI_ALIGN_CENTER;
            {
                auto meta_scope = ccui::row(ui, meta_opts);

                ccui::AvatarOptions avatar{};
                avatar.size = 22.0f;
                ccui::avatar(ui, "Mara Quinn", &avatar);

                ccui::TextOptions author{};
                author.font = CUI_FONT_MEDIUM;
                author.size = 13.0f;
                ccui::text(ui, "Mara Quinn", &author);

                ccui::TextOptions stats{};
                stats.size = 13.0f;
                stats.color = CUI_COLOR_TEXT_MUTED;
                ccui::text(ui, "·  48 songs  ·  3 h 12 min", &stats);
            }

            cui_box meta_gap_opts{};
            meta_gap_opts.height = CUI_PX(4.0f);
            {
                auto meta_gap_scope = ccui::box(ui, meta_gap_opts);
            }

            cui_box actions_opts{};
            actions_opts.gap = 8.0f;
            actions_opts.align = CUI_ALIGN_CENTER;
            actions_opts.wrap = true;
            {
                auto actions_scope = ccui::row(ui, actions_opts);

                ccui::ButtonOptions play{};
                play.icon = s.paused ? CUI_ICON_PLAY : CUI_ICON_PAUSE;
                play.variant = CUI_BUTTON_PRIMARY;
                play.size = CUI_SIZE_LG;
                if (ccui::button(ui, s.paused ? "Play" : "Pause", &play)) s.paused = !s.paused;

                ccui::ButtonOptions shuffle{};
                shuffle.icon = CUI_ICON_SHUFFLE;
                shuffle.size = CUI_SIZE_LG;
                shuffle.variant = s.shuffle ? CUI_BUTTON_SECONDARY : CUI_BUTTON_OUTLINE;
                if (ccui::button(ui, "Shuffle", &shuffle)) s.shuffle = !s.shuffle;

                ccui::ButtonOptions save{};
                save.size = CUI_SIZE_LG;
                save.tooltip = "Save to library";
                ccui::icon_button(ui, CUI_ICON_HEART, &save);

                ccui::ButtonOptions download{};
                download.size = CUI_SIZE_LG;
                download.tooltip = "Download";
                ccui::icon_button(ui, CUI_ICON_DOWNLOAD, &download);

                ccui::MenuOptions more{};
                more.icon = CUI_ICON_ELLIPSIS;
                more.icon_only = true;
                more.variant = CUI_BUTTON_GHOST;
                auto more_scope = ccui::menu(ui, "More", more);
                if (more_scope) {
                    ccui::MenuItemOptions queue{};
                    queue.icon = CUI_ICON_LIST;
                    ccui::menu_item(ui, "Add to queue", &queue);

                    ccui::MenuItemOptions share{};
                    share.icon = CUI_ICON_SHARE_2;
                    ccui::menu_item(ui, "Share", &share);
                }
            }
        }
    }
}

void track_list(ccui::ContextRef ui, AppState& s) {
    /* a phone shows the title, the artist and the length */
    const bool album = ccui::viewport_size(ui).x >= 600.0f;

    cui_box tracks_column_opts{};
    tracks_column_opts.width = CUI_FILL;
    tracks_column_opts.gap = 2.0f;
    {
        auto tracks_column_scope = ccui::column(ui, tracks_column_opts);

        cui_box header_row_opts{};
        header_row_opts.width = CUI_FILL;
        header_row_opts.pad_x = 14.0f;
        header_row_opts.pad_bottom = 8.0f;
        header_row_opts.gap = 14.0f;
        header_row_opts.align = CUI_ALIGN_CENTER;
        {
            auto header_row_scope = ccui::row(ui, header_row_opts);

            ccui::TextOptions header_number{};
            header_number.size = 12.0f;
            header_number.color = CUI_COLOR_TEXT_MUTED;
            header_number.width = CUI_PX(18.0f);
            header_number.align = CUI_TEXT_CENTER;
            ccui::text(ui, "#", &header_number);

            ccui::TextOptions header_title{};
            header_title.size = 12.0f;
            header_title.color = CUI_COLOR_TEXT_MUTED;
            header_title.width = CUI_FILL;
            ccui::text(ui, "Title", &header_title);

            if (album) {
                ccui::TextOptions header_album{};
                header_album.size = 12.0f;
                header_album.color = CUI_COLOR_TEXT_MUTED;
                header_album.width = CUI_PX(180.0f);
                ccui::text(ui, "Album", &header_album);
            }

            cui_box like_space_opts{};
            like_space_opts.width = CUI_PX(28.0f);
            {
                auto like_space_scope = ccui::box(ui, like_space_opts);
            }

            cui_box length_head_opts{};
            length_head_opts.width = CUI_PX(44.0f);
            length_head_opts.align = CUI_ALIGN_END;
            {
                auto length_head_scope = ccui::box(ui, length_head_opts);
                ccui::icon(ui, CUI_ICON_CLOCK, 14.0f, CUI_COLOR_TEXT_MUTED);
            }
        }

        ccui::separator(ui);

        cui_box header_gap_opts{};
        header_gap_opts.height = CUI_PX(6.0f);
        {
            auto header_gap_scope = ccui::box(ui, header_gap_opts);
        }

        auto tracks_id = ccui::id_scope(ui, "tracks");
        for (int i = 0; i < kTrackCount; ++i) {
            const Track& t = kTracks[i];
            const bool playing = s.playing == i;
            auto track_id = ccui::id_scope(ui, i);

            cui_box track_box_opts{};
            track_box_opts.dir = CUI_STACK;
            track_box_opts.width = CUI_FILL;
            track_box_opts.height = CUI_PX(56.0f);
            {
                auto track_box_scope = ccui::box(ui, track_box_opts);

                if (row_background(ui, playing)) {
                    s.playing = i;
                    s.position = 0.0f;
                    s.paused = false;
                }

                cui_box track_row_opts{};
                track_row_opts.width = CUI_FILL;
                track_row_opts.height = CUI_FILL;
                track_row_opts.pad_x = 14.0f;
                track_row_opts.gap = 14.0f;
                track_row_opts.align = CUI_ALIGN_CENTER;
                {
                    auto track_row_scope = ccui::row(ui, track_row_opts);

                    if (playing && !s.paused) {
                        EqPaint e{};
                        e.t = static_cast<float>(s.time);
                        cui_canvas(ui.get(), "eq", CUI_PX(18.0f), CUI_PX(16.0f), paint_eq, &e,
                                   sizeof e);
                    } else {
                        char n[8];
                        std::snprintf(n, sizeof n, "%d", i + 1);
                        ccui::TextOptions number{};
                        number.size = 13.0f;
                        number.color = playing ? CUI_COLOR_ACCENT : CUI_COLOR_TEXT_MUTED;
                        number.width = CUI_PX(18.0f);
                        number.align = CUI_TEXT_CENTER;
                        number.tabular = true;
                        ccui::text(ui, n, &number);
                    }

                    cui_box track_main_opts{};
                    track_main_opts.gap = 12.0f;
                    track_main_opts.width = CUI_FILL;
                    track_main_opts.align = CUI_ALIGN_CENTER;
                    {
                        auto track_main_scope = ccui::row(ui, track_main_opts);

                        cover(ui, "art", t.art, 40.0f, 8.0f);

                        cui_box track_labels_opts{};
                        track_labels_opts.gap = 1.0f;
                        track_labels_opts.width = CUI_FILL;
                        {
                            auto track_labels_scope = ccui::column(ui, track_labels_opts);

                            ccui::TextOptions track_title{};
                            track_title.font = CUI_FONT_MEDIUM;
                            track_title.nowrap = true;
                            track_title.color =
                                playing ? CUI_COLOR_ACCENT : CUI_COLOR_FOREGROUND;
                            ccui::text(ui, t.title, &track_title);

                            ccui::TextOptions track_artist{};
                            track_artist.size = 13.0f;
                            track_artist.color = CUI_COLOR_TEXT_SECONDARY;
                            track_artist.nowrap = true;
                            ccui::text(ui, t.artist, &track_artist);
                        }
                    }

                    if (album) {
                        ccui::TextOptions track_album{};
                        track_album.size = 13.0f;
                        track_album.color = CUI_COLOR_TEXT_SECONDARY;
                        track_album.width = CUI_PX(180.0f);
                        track_album.nowrap = true;
                        ccui::text(ui, t.album, &track_album);
                    }

                    ccui::ButtonOptions like{};
                    like.size = CUI_SIZE_SM;
                    like.color = s.liked[i] ? CUI_COLOR_ACCENT : CUI_COLOR_TEXT_MUTED;
                    like.tooltip = s.liked[i] ? "Remove from liked" : "Like";
                    if (ccui::icon_button(ui, CUI_ICON_HEART, &like)) s.liked[i] = !s.liked[i];

                    char d[16];
                    fmt_time(d, sizeof d, t.seconds);
                    ccui::TextOptions duration{};
                    duration.size = 13.0f;
                    duration.color = CUI_COLOR_TEXT_SECONDARY;
                    duration.width = CUI_PX(44.0f);
                    duration.align = CUI_TEXT_RIGHT;
                    duration.tabular = true;
                    ccui::text(ui, d, &duration);
                }
            }
        }
    }
}

void made_for_you(ccui::ContextRef ui) {
    static const char* names[] = {"Daily Mix 1", "Focus Flow", "Discover Weekly",
                                  "Release Radar"};
    static const char* desc[] = {"Hollis & Grey, Kaito Mori and more", "Instrumental, no lyrics",
                                 "New music picked for you",
                                 "Fresh from artists you follow"};

    cui_box header_opts{};
    header_opts.width = CUI_FILL;
    header_opts.align = CUI_ALIGN_CENTER;
    {
        auto header_scope = ccui::row(ui, header_opts);

        ccui::TextOptions heading{};
        heading.font = CUI_FONT_DISPLAY;
        heading.size = 20.0f;
        heading.width = CUI_FILL;
        ccui::text(ui, "Made for you", &heading);

        ccui::ButtonOptions show_all{};
        show_all.variant = CUI_BUTTON_GHOST;
        show_all.size = CUI_SIZE_SM;
        show_all.icon_right = CUI_ICON_ARROW_RIGHT;
        ccui::button(ui, "Show all", &show_all);
    }

    cui_box grid_opts{};
    grid_opts.dir = CUI_GRID;
    grid_opts.columns = 4;
    grid_opts.min_column_width = 160.0f;
    grid_opts.gap = 16.0f;
    grid_opts.width = CUI_FILL;
    {
        auto grid_scope = ccui::box(ui, grid_opts);

        for (int i = 0; i < 4; ++i) {
            auto card_id = ccui::id_scope(ui, i);

            cui_card_opts card{};
            card.pad = 12.0f;
            card.gap = 10.0f;
            card.hoverable = true;
            {
                auto card_scope = ccui::card(ui, card);

                ArtPaint a{};
                a.art = (i + 2) % 6;
                a.radius = 10.0f;
                a.icon = false;
                cui_canvas(ui.get(), "art", CUI_FILL, CUI_PX(150.0f), paint_art, &a, sizeof a);

                cui_box card_labels_opts{};
                card_labels_opts.gap = 2.0f;
                card_labels_opts.width = CUI_FILL;
                {
                    auto card_labels_scope = ccui::column(ui, card_labels_opts);

                    ccui::TextOptions mix_name{};
                    mix_name.font = CUI_FONT_MEDIUM;
                    mix_name.nowrap = true;
                    ccui::text(ui, names[i], &mix_name);

                    ccui::TextOptions mix_desc{};
                    mix_desc.size = 12.0f;
                    mix_desc.color = CUI_COLOR_TEXT_SECONDARY;
                    mix_desc.nowrap = true;
                    ccui::text(ui, desc[i], &mix_desc);
                }
            }
        }
    }
}

void player_bar(ccui::ContextRef ui, AppState& s) {
    const Track& t = kTracks[s.playing];
    const bool narrow = compact(ui);

    cui_box bar_opts{};
    bar_opts.width = CUI_FILL;
    bar_opts.height = CUI_PX(narrow ? 72.0f : 84.0f);
    bar_opts.pad_x = narrow ? 12.0f : 20.0f;
    bar_opts.gap = narrow ? 8.0f : 24.0f;
    bar_opts.align = CUI_ALIGN_CENTER;
    bar_opts.bg = CUI_COLOR_SURFACE;
    {
        auto bar_scope = ccui::row(ui, bar_opts);

        cui_box now_playing_opts{};
        now_playing_opts.width = narrow ? CUI_FILL : CUI_PX(300.0f);
        now_playing_opts.gap = 12.0f;
        now_playing_opts.align = CUI_ALIGN_CENTER;
        {
            auto now_playing_scope = ccui::row(ui, now_playing_opts);

            cover(ui, "now-art", t.art, 52.0f, 10.0f);

            cui_box now_labels_opts{};
            now_labels_opts.gap = 2.0f;
            now_labels_opts.width = CUI_FILL;
            {
                auto now_labels_scope = ccui::column(ui, now_labels_opts);

                ccui::TextOptions now_title{};
                now_title.font = CUI_FONT_MEDIUM;
                now_title.nowrap = true;
                ccui::text(ui, t.title, &now_title);

                ccui::TextOptions now_artist{};
                now_artist.size = 12.0f;
                now_artist.color = CUI_COLOR_TEXT_SECONDARY;
                now_artist.nowrap = true;
                ccui::text(ui, t.artist, &now_artist);
            }

            const bool liked = s.liked[s.playing];
            ccui::ButtonOptions like{};
            like.size = CUI_SIZE_SM;
            like.color = liked ? CUI_COLOR_ACCENT : CUI_COLOR_TEXT_MUTED;
            like.tooltip = liked ? "Remove from liked" : "Like";
            if (ccui::icon_button(ui, CUI_ICON_HEART, &like)) s.liked[s.playing] = !liked;
        }

        if (narrow) {   /* a mini player: play and skip; the full controls need the width */
            ccui::ButtonOptions mini_play{};
            mini_play.variant = CUI_BUTTON_PRIMARY;
            mini_play.size = CUI_SIZE_LG;
            mini_play.tooltip = s.paused ? "Play" : "Pause";
            if (ccui::icon_button(ui, s.paused ? CUI_ICON_PLAY : CUI_ICON_PAUSE, &mini_play))
                s.paused = !s.paused;

            ccui::ButtonOptions mini_next{};
            mini_next.tooltip = "Next";
            if (ccui::icon_button(ui, CUI_ICON_SKIP_FORWARD, &mini_next)) {
                s.playing = (s.playing + 1) % kTrackCount;
                s.position = 0.0f;
            }
            return;
        }

        cui_box transport_opts{};
        transport_opts.width = CUI_FILL;
        transport_opts.gap = 6.0f;
        transport_opts.align = CUI_ALIGN_CENTER;
        {
            auto transport_scope = ccui::column(ui, transport_opts);

            cui_box controls_opts{};
            controls_opts.gap = 10.0f;
            controls_opts.align = CUI_ALIGN_CENTER;
            {
                auto controls_scope = ccui::row(ui, controls_opts);

                ccui::ButtonOptions shuffle{};
                shuffle.size = CUI_SIZE_SM;
                shuffle.selected = s.shuffle;
                shuffle.color = s.shuffle ? CUI_COLOR_ACCENT : CUI_TRANSPARENT;
                shuffle.tooltip = "Shuffle";
                if (ccui::icon_button(ui, CUI_ICON_SHUFFLE, &shuffle)) s.shuffle = !s.shuffle;

                ccui::ButtonOptions previous{};
                previous.tooltip = "Previous";
                if (ccui::icon_button(ui, CUI_ICON_SKIP_BACK, &previous)) {
                    s.playing = (s.playing + kTrackCount - 1) % kTrackCount;
                    s.position = 0.0f;
                }

                ccui::ButtonOptions play{};
                play.variant = CUI_BUTTON_PRIMARY;
                play.size = CUI_SIZE_LG;
                play.tooltip = s.paused ? "Play" : "Pause";
                if (ccui::icon_button(ui, s.paused ? CUI_ICON_PLAY : CUI_ICON_PAUSE, &play))
                    s.paused = !s.paused;

                ccui::ButtonOptions next{};
                next.tooltip = "Next";
                if (ccui::icon_button(ui, CUI_ICON_SKIP_FORWARD, &next)) {
                    s.playing = (s.playing + 1) % kTrackCount;
                    s.position = 0.0f;
                }

                ccui::ButtonOptions repeat{};
                repeat.size = CUI_SIZE_SM;
                repeat.tooltip = "Repeat";
                ccui::icon_button(ui, CUI_ICON_REPEAT, &repeat);
            }

            cui_box progress_opts{};
            progress_opts.width = CUI_FILL;
            progress_opts.gap = 12.0f;
            progress_opts.align = CUI_ALIGN_CENTER;
            {
                auto progress_scope = ccui::row(ui, progress_opts);

                char a[16];
                char b[16];
                fmt_time(a, sizeof a, static_cast<int>(s.position));
                fmt_time(b, sizeof b, t.seconds);

                ccui::TextOptions elapsed{};
                elapsed.size = 12.0f;
                elapsed.color = CUI_COLOR_TEXT_MUTED;
                elapsed.tabular = true;
                elapsed.width = CUI_PX(36.0f);
                elapsed.align = CUI_TEXT_RIGHT;
                ccui::text(ui, a, &elapsed);

                ccui::SliderOptions position{};
                position.width = CUI_FILL;
                ccui::slider(ui, "##position", s.position, 0.0f,
                             static_cast<float>(t.seconds), &position);

                ccui::TextOptions total{};
                total.size = 12.0f;
                total.color = CUI_COLOR_TEXT_MUTED;
                total.tabular = true;
                total.width = CUI_PX(36.0f);
                ccui::text(ui, b, &total);
            }
        }

        cui_box extras_opts{};
        extras_opts.width = CUI_PX(300.0f);
        extras_opts.gap = 8.0f;
        extras_opts.align = CUI_ALIGN_CENTER;
        extras_opts.justify = CUI_JUSTIFY_END;
        {
            auto extras_scope = ccui::row(ui, extras_opts);

            ccui::ButtonOptions lyrics{};
            lyrics.size = CUI_SIZE_SM;
            lyrics.tooltip = "Lyrics";
            ccui::icon_button(ui, CUI_ICON_MIC, &lyrics);

            ccui::ButtonOptions queue{};
            queue.size = CUI_SIZE_SM;
            queue.tooltip = "Queue";
            ccui::icon_button(ui, CUI_ICON_LIST, &queue);

            ccui::icon(ui, s.volume > 0.0f ? CUI_ICON_VOLUME_2 : CUI_ICON_VOLUME_X, 16.0f,
                       CUI_COLOR_TEXT_SECONDARY);

            ccui::SliderOptions volume{};
            volume.width = CUI_PX(110.0f);
            ccui::slider(ui, "##volume", s.volume, 0.0f, 100.0f, &volume);
        }
    }
}

void frame(ccui::ContextRef ui, AppState& s) {
    const double now = ccui::time(ui);
    float dt = s.time > 0.0 ? static_cast<float>(now - s.time) : 0.0f;
    if (dt > 0.25f) dt = 0.25f;
    s.time = now;
    if (!s.paused) {
        s.position += dt;
        if (s.position >= static_cast<float>(kTracks[s.playing].seconds)) {
            s.playing = (s.playing + 1) % kTrackCount;
            s.position = 0.0f;
        }
        ccui::request_redraw(ui);   /* keep the clock and the equalizer moving */
    }
    if (!ccui::wants_keyboard(ui) && ccui::key_pressed(ui, CUI_KEY_SPACE)) s.paused = !s.paused;

    cui_box page_opts{};
    page_opts.width = CUI_FILL;
    page_opts.height = CUI_FILL;
    page_opts.bg = CUI_COLOR_BACKGROUND;
    {
        auto page_scope = ccui::column(ui, page_opts);

        const bool narrow = compact(ui);
        if (!narrow) s.drawer = false;

        cui_box body_opts{};
        body_opts.width = CUI_FILL;
        body_opts.height = CUI_FILL;
        body_opts.align = CUI_ALIGN_STRETCH;
        {
            auto body_scope = ccui::row(ui, body_opts);

            if (!narrow) {
                sidebar(ui, s);
                ccui::separator(ui);
            }

            cui_box content_opts{};
            content_opts.width = CUI_FILL;
            {
                auto content_scope = ccui::column(ui, content_opts);

                cui_box topbar_opts{};
                topbar_opts.width = CUI_FILL;
                topbar_opts.pad_x = narrow ? 12.0f : 32.0f;
                topbar_opts.pad_y = 14.0f;
                topbar_opts.gap = 8.0f;
                topbar_opts.align = CUI_ALIGN_CENTER;
                {
                    auto topbar_scope = ccui::row(ui, topbar_opts);

                    if (narrow) {
                        ccui::ButtonOptions drawer_button{};
                        drawer_button.tooltip = "Library";
                        if (ccui::icon_button(ui, CUI_ICON_MENU, &drawer_button)) s.drawer = true;
                    } else {
                        ccui::ButtonOptions back{};
                        back.tooltip = "Back";
                        ccui::icon_button(ui, CUI_ICON_CHEVRON_LEFT, &back);

                        ccui::ButtonOptions forward{};
                        forward.tooltip = "Forward";
                        ccui::icon_button(ui, CUI_ICON_CHEVRON_RIGHT, &forward);
                    }

                    cui_box search_opts{};
                    search_opts.width = CUI_GROW(4.0f);
                    search_opts.max_width = 320.0f;
                    {
                        auto search_scope = ccui::box(ui, search_opts);

                        ccui::InputOptions search_input{};
                        search_input.placeholder = "Songs, artists, podcasts";
                        ccui::search(ui, "search", s.search, sizeof s.search, &search_input);
                    }

                    ccui::spacer(ui);

                    ccui::ButtonOptions bell{};
                    bell.tooltip = "What's new";
                    ccui::icon_button(ui, CUI_ICON_BELL, &bell);

                    ccui::AvatarOptions avatar{};
                    avatar.size = 30.0f;
                    ccui::avatar(ui, "Mara Quinn", &avatar);
                }

                cui_scroll_opts scroll_opts{};
                scroll_opts.id = "main";
                scroll_opts.pad = narrow ? 16.0f : 32.0f;
                scroll_opts.gap = narrow ? 20.0f : 28.0f;
                scroll_opts.fade_edges = true;
                {
                    auto scroll_scope = ccui::scroll(ui, scroll_opts);

                    hero(ui, s);
                    track_list(ui, s);
                    made_for_you(ui);
                }
            }
        }

        ccui::separator(ui);

        player_bar(ui, s);
    }

    cui_sheet_opts sheet_opts{};
    sheet_opts.side = CUI_SIDE_LEFT;
    sheet_opts.size = 300.0f;
    {
        auto sheet_scope = ccui::sheet(ui, "Tempo", s.drawer, sheet_opts);
        if (sheet_scope) library(ui, s);
    }
}

}  // namespace

int main() {
    AppState state{};
    state.position = 74.0f;
    state.volume = 70.0f;
    state.liked[0] = true;
    state.liked[2] = true;

    cui_app_desc desc{};
    desc.title = "Tempo";
    desc.width = 1440;
    desc.height = 1180;
    desc.theme = CUI_THEME_DARK;
    desc.accent = CUI_ACCENT_CORAL;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
