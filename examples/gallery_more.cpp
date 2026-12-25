/* Extended gallery pages: the newer components, one page per family.
 *
 * The CCUI port of CUI/examples/gallery_more.c. Every page keeps the state and
 * the behavior of its C counterpart; the pages keep their state in function
 * statics, exactly as the C source does. */
#include "gallery.hpp"

#include <ccui/components.hpp>
#include <ccui/render.hpp>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace gallery {
namespace {

/* ---- actions ---------------------------------------------------------- */

void page_actions(ccui::ContextRef ui) {
    static bool format[4] = {true, false, false, false};
    static bool align[3] = {true, false, false};
    static cui_status save_status = CUI_STATUS_IDLE;
    static double status_at = 0;
    static cui_reaction reactions[4] = {
        {CUI_ICON_THUMBS_UP, 12, true},
        {CUI_ICON_HEART, 4, false},
        {CUI_ICON_ROCKET, 7, false},
        {CUI_ICON_SMILE, 2, false},
    };
    static int dial_choice = -1;
    static int theme_mode = -1;
    static int deleted = 0;
    static int split_choice = -1;

    section(ui, "Split button", "A main action with related actions one click away.");
    cui_box split_row{};
    split_row.gap = 12;
    split_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, split_row);
        static const char* items[] = {"Save as draft", "Save and publish", "Schedule…"};
        static const char* icons[] = {CUI_ICON_FILE_TEXT, CUI_ICON_SEND, CUI_ICON_CLOCK};

        ccui::SplitButtonOptions save{};
        save.item_icons = icons;
        save.icon = CUI_ICON_SAVE;
        const int r = ccui::split_button(ui, "Save", items, 3, &save);
        if (r >= 0) split_choice = r;

        ccui::SplitButtonOptions export_opts{};
        export_opts.variant = CUI_BUTTON_OUTLINE;
        export_opts.icon = CUI_ICON_DOWNLOAD;
        ccui::split_button(ui, "Export", items, 3, &export_opts);

        if (split_choice >= 0) {
            ccui::muted(ui, split_choice == 0 ? "Saved" : items[split_choice - 1]);
        }
    }

    section(ui, "Toggle group",
            "Independent toggles for toolbars, or exclusive like radio buttons.");
    cui_box toggle_row{};
    toggle_row.gap = 12;
    toggle_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, toggle_row);

        static const char* labels[] = {"Bold", "Italic", "Underline", "Code"};
        static const char* icons[] = {CUI_ICON_BOLD, CUI_ICON_ITALIC, CUI_ICON_UNDERLINE,
                                      CUI_ICON_CODE};
        ccui::ToggleGroupOptions mark{};
        mark.icons = icons;
        mark.icon_only = true;
        ccui::toggle_group(ui, "format", labels, 4, format, &mark);

        static const char* align_labels[] = {"Left", "Center", "Right"};
        static const char* align_icons[] = {CUI_ICON_ALIGN_LEFT, CUI_ICON_LIST, CUI_ICON_MENU};
        ccui::ToggleGroupOptions alignment{};
        alignment.icons = align_icons;
        alignment.exclusive = true;
        ccui::toggle_group(ui, "align", align_labels, 3, align, &alignment);
    }

    section(ui, "Morphing buttons",
            "Confirm before destroying, and show the result of work in place.");
    cui_box morph_row{};
    morph_row.gap = 12;
    morph_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, morph_row);

        ccui::ConfirmOptions remove{};
        remove.icon = CUI_ICON_TRASH_2;
        if (ccui::confirm_button(ui, "Delete project", &remove)) ++deleted;

        ccui::StatusButtonOptions save{};
        save.icon = CUI_ICON_SAVE;
        save.success_label = "Saved";
        if (ccui::status_button(ui, "Save changes", save_status, &save)) {
            save_status = CUI_STATUS_BUSY;
            status_at = ccui::time(ui);
        }
        const double age = ccui::time(ui) - status_at;
        if (save_status == CUI_STATUS_BUSY && age > 1.4) {
            save_status = CUI_STATUS_SUCCESS;
            status_at = ccui::time(ui);
        } else if (save_status == CUI_STATUS_SUCCESS && age > 1.6) {
            save_status = CUI_STATUS_IDLE;
        }
        if (save_status != CUI_STATUS_IDLE) ccui::request_redraw(ui);
        if (deleted) ccui::muted(ui, "Project deleted");
    }

    section(ui, "Reactions", "Counts roll when they change.");
    ccui::reactions(ui, "reactions", reactions, 4);

    section(ui, "Theme",
            "A compact switcher and a single toggle that morphs between sun and moon.");
    cui_box theme_row{};
    theme_row.gap = 16;
    theme_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, theme_row);
        ccui::theme_switcher(ui, theme_mode, true);
        ccui::theme_toggle(ui);
    }

    section(ui, "User menu", "Account trigger for sidebars and headers.");
    cui_box user_box{};
    user_box.width = CUI_PX(260);
    {
        auto box_scope = ccui::box(ui, user_box);

        ccui::UserMenuOptions who{};
        who.detail = "maya@fieldwork.studio";
        who.status = "online";
        who.placement = CUI_PLACE_BOTTOM_START;
        if (auto menu = ccui::user_menu(ui, "Maya Okafor", who)) {
            ccui::MenuItemOptions profile{};
            profile.icon = CUI_ICON_USER;
            profile.shortcut = "Ctrl P";
            ccui::menu_item(ui, "Profile", &profile);

            ccui::MenuItemOptions billing{};
            billing.icon = CUI_ICON_CREDIT_CARD;
            ccui::menu_item(ui, "Billing", &billing);

            ccui::MenuItemOptions settings{};
            settings.icon = CUI_ICON_SETTINGS;
            settings.shortcut = "Ctrl ,";
            ccui::menu_item(ui, "Settings", &settings);

            ccui::menu_separator(ui);

            ccui::MenuItemOptions logout{};
            logout.icon = CUI_ICON_LOG_OUT;
            ccui::menu_item(ui, "Log out", &logout);
        }
    }

    section(ui, "Swipe actions", "Drag a row sideways or swipe with two fingers.");
    cui_card_opts swipe_card{};
    swipe_card.pad = 6;
    swipe_card.gap = 6;
    {
        auto card_scope = ccui::card(ui, swipe_card);

        static const cui_swipe_action left[] = {{CUI_ICON_CHECK, "Done", CUI_TONE_SUCCESS}};
        static const cui_swipe_action right[] = {
            {CUI_ICON_ARCHIVE, "Archive", CUI_TONE_INFO},
            {CUI_ICON_TRASH_2, "Delete", CUI_TONE_DANGER},
        };
        static const char* titles[] = {"Review the design tokens",
                                       "Reply to Jonas about the release",
                                       "Book the offsite venue"};
        for (int i = 0; i < 3; ++i) {
            auto id = ccui::id_scope(ui, i);
            auto swipe = ccui::swipe_item(ui, "row", left, 1, right, 2);

            ccui::icon(ui, CUI_ICON_CIRCLE, 16, CUI_COLOR_TEXT_MUTED);

            ccui::TextOptions title{};
            title.width = CUI_FILL;
            title.nowrap = true;
            ccui::text(ui, titles[i], &title);

            ccui::TextOptions when{};
            when.size = 12;
            when.color = CUI_COLOR_TEXT_MUTED;
            ccui::text(ui, "Today", &when);

            const int action = swipe.end();
            if (action >= 0) {
                ccui::ToastOptions toast{};
                toast.tone = action == 101 ? CUI_TONE_DANGER : CUI_TONE_SUCCESS;
                ccui::toast(ui, action == 0 ? "Marked as done" : action == 100 ? "Archived" : "Deleted",
                            &toast);
            }
        }
    }

    section(ui, "Speed dial", "A floating action button that fans out related actions.");
    cui_box dial_row{};
    dial_row.gap = 16;
    dial_row.align = CUI_ALIGN_CENTER;
    dial_row.height = CUI_PX(80);
    {
        auto row_scope = ccui::row(ui, dial_row);
        static const cui_speed_action actions[] = {
            {CUI_ICON_FILE_TEXT, "New note"},
            {CUI_ICON_IMAGE, "Upload image"},
            {CUI_ICON_MIC, "Record memo"},
        };
        ccui::SpeedDialOptions dial{};
        dial.tooltip = "Create";
        const int choice = ccui::speed_dial(ui, "dial", actions, 3, &dial);
        if (choice >= 0) dial_choice = choice;
        if (dial_choice >= 0) ccui::muted(ui, actions[dial_choice].label);
    }
}

/* ---- smart inputs ------------------------------------------------------ */

void page_inputs(ccui::ContextRef ui) {
    static char title[128] = "Q3 roadmap";
    static char owner[64] = "Jonas Berg";
    static float opacity = 80;
    static float radius = 12;
    static float blur = 24;
    static double amount = 1249.5;
    static double salary = 98000;
    static cui_key_combo combo = {CUI_MOD_PRIMARY | CUI_MOD_SHIFT, CUI_KEY_P};
    static cui_key_combo combo2 = {0, CUI_KEY_NONE};
    static char url[96] = "cui.dev";
    static char weight[16] = "72";

    section(ui, "Inline edit", "Click the text to edit it in place. Enter saves, Esc cancels.");
    cui_box inline_box{};
    inline_box.gap = 6;
    {
        auto column_scope = ccui::column(ui, inline_box);

        ccui::InlineEditOptions heading{};
        heading.font = CUI_FONT_DISPLAY;
        heading.size = 26;
        ccui::inline_edit(ui, "title", title, sizeof title, &heading);

        ccui::InlineEditOptions owner_opts{};
        owner_opts.placeholder = "Add an owner";
        ccui::inline_edit(ui, "owner", owner, sizeof owner, &owner_opts);
    }

    section(ui, "Scrub fields",
            "Drag sideways to change the value, Shift for fine steps, click to type.");
    cui_box scrub_row{};
    scrub_row.gap = 12;
    scrub_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, scrub_row);

        ccui::ScrubOptions opacity_opts{};
        opacity_opts.suffix = "%";
        ccui::scrub(ui, "Opacity", opacity, 0, 100, &opacity_opts);

        ccui::ScrubOptions radius_opts{};
        radius_opts.step = 0.5f;
        radius_opts.format = "%.1f";
        radius_opts.suffix = "px";
        ccui::scrub(ui, "Radius", radius, 0, 48, &radius_opts);

        ccui::ScrubOptions blur_opts{};
        blur_opts.suffix = "px";
        blur_opts.width = CUI_PX(140);
        ccui::scrub(ui, "Blur", blur, 0, 80, &blur_opts);
    }

    section(ui, "Money", "Grouped digits at rest, plain digits while typing.");
    cui_box money_row{};
    money_row.gap = 12;
    money_row.align = CUI_ALIGN_START;
    {
        auto row_scope = ccui::row(ui, money_row);

        cui_box amount_box{};
        amount_box.width = CUI_PX(240);
        {
            auto box_scope = ccui::box(ui, amount_box);
            ccui::MoneyOptions amount_opts{};
            amount_opts.label = "Amount";
            amount_opts.code = "USD";
            ccui::money_input(ui, "amount", amount, &amount_opts);
        }

        cui_box salary_box{};
        salary_box.width = CUI_PX(240);
        {
            auto box_scope = ccui::box(ui, salary_box);
            ccui::MoneyOptions salary_opts{};
            salary_opts.label = "Salary";
            salary_opts.symbol = "€";
            salary_opts.code = "EUR";
            salary_opts.decimals = -1;
            salary_opts.hint = "Gross per year";
            ccui::money_input(ui, "salary", salary, &salary_opts);
        }
    }

    section(ui, "Prefix and suffix",
            "Any text field can carry muted text before and after the value.");
    cui_box affix_row{};
    affix_row.gap = 12;
    affix_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, affix_row);

        ccui::InputOptions url_opts{};
        url_opts.prefix = "https://";
        url_opts.width = CUI_PX(260);
        ccui::input(ui, "url", url, sizeof url, &url_opts);

        ccui::InputOptions weight_opts{};
        weight_opts.suffix = "kg";
        weight_opts.width = CUI_PX(120);
        ccui::input(ui, "weight", weight, sizeof weight, &weight_opts);
    }

    section(ui, "Shortcut recorder", "Click, then press a combination. Backspace clears.");
    cui_box recorder_row{};
    recorder_row.gap = 12;
    recorder_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, recorder_row);
        ccui::shortcut_recorder(ui, "palette-key", combo);
        ccui::ShortcutRecorderOptions record{};
        record.placeholder = "Record shortcut";
        ccui::shortcut_recorder(ui, "search-key", combo2, &record);
    }

    static char message[160] = "Release notes are up ";
    static char recent[256] = {};
    static int tone = 0;
    section(ui, "Emoji picker",
            "Search by name, jump by group, pick a skin tone. Recent emoji come first.");
    cui_box emoji_row{};
    emoji_row.gap = 8;
    emoji_row.align = CUI_ALIGN_CENTER;
    emoji_row.width = CUI_FILL;
    emoji_row.max_width = 480;
    {
        auto row_scope = ccui::row(ui, emoji_row);

        ccui::InputOptions message_opts{};
        message_opts.width = CUI_FILL;
        ccui::input(ui, "message", message, sizeof message, &message_opts);

        ccui::ButtonOptions smile{};
        smile.tooltip = "Emoji";
        if (ccui::icon_button(ui, CUI_ICON_SMILE, &smile)) ccui::popover_toggle(ui, "emoji-pop");

        ccui::PopoverOptions pop{};
        pop.placement = CUI_PLACE_BOTTOM_END;
        pop.width = 340;
        pop.pad = 0;
        if (auto popover = ccui::popover(ui, "emoji-pop", pop)) {
            ccui::EmojiPickerOptions picker{};
            picker.recent = recent;
            picker.recent_cap = sizeof recent;
            picker.tone = &tone;
            picker.height = 260;
            const char* emoji = ccui::emoji_picker(ui, "emoji", &picker);
            if (emoji && std::strlen(message) + std::strlen(emoji) < sizeof message) {
                std::strcat(message, emoji);
                ccui::popover_close(ui, "emoji-pop");
            }
        }
    }
}

/* ---- pickers ------------------------------------------------------------ */

void page_pickers(ccui::ContextRef ui) {
    static bool languages[8] = {true, false, true, false, false, true, false, false};
    static cui_date_range range = {{2026, 11, 3}, {2026, 11, 14}};
    static cui_date_range stay = {{2026, 12, 18}, {2026, 12, 27}};
    static int hour = 9;
    static int minute = 30;
    static int hour2 = 18;
    static int minute2 = 45;
    static int day = 13;
    static int month = 10;
    static int year = 6;
    static int dial_hour = 7;
    static int dial_minute = 25;
    static float height = 172;
    static float temperature = 21.5f;
    static float lo = 40, hi = 160;
    static const float bins[] = {2, 4, 7, 12, 18, 26, 31, 29, 34, 40, 37, 30, 24, 22,
                                 18, 15, 11, 9, 7, 5, 4, 3, 2, 1};

    section(ui, "Multi-select", "Chips for the chosen items, checkboxes in the list.");
    static const char* items[] = {"C", "C++", "Rust", "Zig", "Go", "Swift", "Kotlin", "Odin"};
    cui_box multi_row{};
    multi_row.gap = 12;
    multi_row.align = CUI_ALIGN_START;
    {
        auto row_scope = ccui::row(ui, multi_row);
        cui_box multi_box{};
        multi_box.width = CUI_PX(320);
        {
            auto box_scope = ccui::box(ui, multi_box);
            ccui::MultiSelectOptions multi{};
            multi.label = "Languages";
            multi.searchable = true;
            ccui::multi_select(ui, "langs", items, 8, languages, &multi);
        }
    }

    section(ui, "Date range", "Presets on the left, two months to pick a start and an end.");
    cui_box range_row{};
    range_row.gap = 12;
    range_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, range_row);

        ccui::DateRangeOptions range_opts{};
        range_opts.width = CUI_PX(300);
        ccui::date_range_picker(ui, "range", range, &range_opts);

        ccui::DateRangeOptions stay_opts{};
        stay_opts.width = CUI_PX(300);
        stay_opts.no_presets = true;
        ccui::date_range_picker(ui, "stay", stay, &stay_opts);
    }
    {
        auto row_scope = ccui::row(ui);
        cui_card_opts inline_card{};
        inline_card.pad = 16;
        {
            auto card_scope = ccui::card(ui, inline_card);
            /* as wide as its months */
            ccui::range_calendar(ui, "inline-range", stay, 2);
        }
    }

    section(ui, "Time", "A field with hour and minute columns, 24 hour or 12 hour.");
    cui_box time_row{};
    time_row.gap = 12;
    time_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, time_row);
        ccui::time_picker(ui, "start", hour, minute);

        ccui::TimeOptions twelve{};
        twelve.twelve_hour = true;
        twelve.minute_step = 15;
        ccui::time_picker(ui, "end", hour2, minute2, &twelve);
    }

    section(ui, "Wheels and dial",
            "Drag, scroll or use the arrow keys. Several wheels make a date reel.");
    cui_box wheel_row{};
    wheel_row.gap = 32;
    wheel_row.align = CUI_ALIGN_CENTER;
    {
        auto row_scope = ccui::row(ui, wheel_row);

        static const char* days[31];
        static const char* months[12];
        static const char* years[12];
        static char day_buf[31][4];
        static char year_buf[12][6];
        if (!days[0]) {
            static const char* month_names[12] = {"January",   "February", "March",    "April",
                                                   "May",       "June",     "July",     "August",
                                                   "September", "October",  "November", "December"};
            for (int k = 0; k < 31; ++k) {
                std::snprintf(day_buf[k], sizeof day_buf[k], "%d", k + 1);
                days[k] = day_buf[k];
            }
            for (int k = 0; k < 12; ++k) {
                months[k] = month_names[k];
                std::snprintf(year_buf[k], sizeof year_buf[k], "%d", 2020 + k);
                years[k] = year_buf[k];
            }
        }

        cui_card_opts wheel_card{};
        wheel_card.dir = CUI_ROW;
        wheel_card.gap = 0;
        wheel_card.pad = 8;
        {
            auto card_scope = ccui::card(ui, wheel_card);

            ccui::WheelOptions day_opts{};
            day_opts.width = CUI_PX(64);
            day_opts.loop = true;
            day_opts.join_right = true;
            ccui::wheel_picker(ui, "day", days, 31, day, &day_opts);

            ccui::WheelOptions month_opts{};
            month_opts.width = CUI_PX(128);
            month_opts.loop = true;
            month_opts.join_left = true;
            month_opts.join_right = true;
            ccui::wheel_picker(ui, "month", months, 12, month, &month_opts);

            ccui::WheelOptions year_opts{};
            year_opts.width = CUI_PX(80);
            year_opts.loop = true;
            year_opts.join_left = true;
            ccui::wheel_picker(ui, "year", years, 12, year, &year_opts);
        }

        ccui::time_dial(ui, "dial", dial_hour, dial_minute, 232);
    }

    section(ui, "Ruler and histogram",
            "A tape that slides under a fixed marker, and a range over its data.");
    cui_box ruler_row{};
    ruler_row.gap = 24;
    ruler_row.align = CUI_ALIGN_START;
    {
        auto row_scope = ccui::row(ui, ruler_row);

        cui_box ruler_column{};
        ruler_column.width = CUI_FILL;
        ruler_column.gap = 20;
        {
            auto column_scope = ccui::column(ui, ruler_column);

            ccui::RulerOptions height_opts{};
            height_opts.unit = "cm";
            ccui::ruler_slider(ui, "Height", height, 120, 220, &height_opts);

            ccui::RulerOptions temp_opts{};
            temp_opts.step = 0.5f;
            temp_opts.major_every = 4;
            temp_opts.spacing = 14;
            temp_opts.format = "%.1f";
            temp_opts.unit = "°C";
            ccui::ruler_slider(ui, "Temperature", temperature, 10, 30, &temp_opts);
        }

        cui_card_opts hist_card{};
        hist_card.width = CUI_FILL;
        hist_card.gap = 6;
        {
            auto card_scope = ccui::card(ui, hist_card);
            ccui::HistogramOptions hist{};
            hist.format = "$%.0f";
            ccui::histogram_slider(ui, "Price", bins, 24, lo, hi, 0, 240, &hist);
            ccui::muted(ui, "1,204 listings in range");
        }
    }
}

/* ---- capture ------------------------------------------------------------ */

void page_capture(ccui::ContextRef ui) {
    struct AvatarTexture {
        ccui::ContextRef context;
        cui_texture texture = 0;

        ~AvatarTexture() {
            if (texture) cui_image_destroy(context.get(), texture);
        }
    };

    static char last[256] = {};

    section(ui, "Dropzone", "Drop files from your desktop, or click to browse.");
    ccui::DropzoneOptions drop{};
    drop.description = "PNG, JPG or PDF, up to 25 MB";
    drop.accept = "png;jpg;jpeg;pdf";
    const int count = ccui::dropzone(ui, "files", &drop);
    if (count > 0) std::snprintf(last, sizeof last, "%s", ccui::dropped_file(ui, 0));

    cui_box drop_row{};
    drop_row.gap = 12;
    drop_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, drop_row);

        cui_box compact_box{};
        compact_box.width = CUI_FILL;
        {
            auto box_scope = ccui::box(ui, compact_box);
            ccui::DropzoneOptions compact{};
            compact.compact = true;
            compact.title = "Attach a file";
            compact.description = "Any type";
            ccui::dropzone(ui, "compact", &compact);
        }

        cui_box images_box{};
        images_box.width = CUI_FILL;
        {
            auto box_scope = ccui::box(ui, images_box);
            ccui::DropzoneOptions images{};
            images.compact = true;
            images.title = "Add images";
            images.description = "PNG or JPG";
            images.icon = CUI_ICON_IMAGE;
            images.accept = "png;jpg;jpeg";
            ccui::dropzone(ui, "images", &images);
        }
    }
    if (last[0]) ccui::muted(ui, last);

    section(ui, "Avatar upload", "Drop an image on the avatar.");
    cui_box avatar_row{};
    avatar_row.gap = 20;
    avatar_row.align = CUI_ALIGN_CENTER;
    {
        auto row_scope = ccui::row(ui, avatar_row);

        AvatarTexture& avatar =
            ccui::state<AvatarTexture>(ui, ccui::make_id(ui, "gallery-avatar"));
        avatar.context = ui;
        ccui::avatar_upload(ui, "avatar", "Maya Okafor", &avatar.texture, 88);

        cui_box avatar_text{};
        avatar_text.gap = 4;
        {
            auto column_scope = ccui::column(ui, avatar_text);
            ccui::label(ui, "Profile photo");
            ccui::secondary(ui, "At least 256 by 256 pixels.");
        }
    }

    section(ui, "Signature",
            "Draw with the mouse or a pen. Faster strokes are thinner, like ink.");
    cui_box signature_box{};
    signature_box.width = CUI_PX(520);
    {
        auto box_scope = ccui::box(ui, signature_box);
        ccui::SignatureOptions signature{};
        signature.height = 180;
        ccui::signature_pad(ui, "signature", &signature);
    }
}

/* ---- disclosure and feedback --------------------------------------------- */

/* The picture the veil and the result card show; built in the canvas section. */
cui_texture canvas_picture(ccui::ContextRef ui);

void page_disclosure(ccui::ContextRef ui) {
    static bool banner_open = true;
    static bool card_one = true;
    static bool card_two = false;
    static cui_check_step steps[] = {
        {"Create your workspace", "Pick a name and invite your team.", "Create", true},
        {"Connect a repository", "Link GitHub or GitLab to sync issues and pull requests.",
         "Connect", false},
        {"Import your data", "Bring tasks over from a CSV or another tool.", "Import", false},
        {"Turn on notifications", "Get pinged when something needs you.", "Enable", false},
    };
    static int deleted = 0;

    ccui::BannerOptions banner{};
    banner.action = "Read the notes";
    banner.dismissible = true;
    if (ccui::banner(ui, "CUI 1.1 is out: data grid, kanban and forty new components.",
                     banner_open, &banner)) {
        ccui::toast(ui, "Opening release notes");
    }
    if (!banner_open) {
        ccui::ButtonOptions show{};
        show.size = CUI_SIZE_SM;
        if (ccui::button(ui, "Show the banner again", &show)) banner_open = true;
    }

    section(ui, "Hover card", "Rest the pointer on a name.");
    cui_box hover_row{};
    hover_row.gap = 6;
    hover_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, hover_row);
        ccui::text(ui, "Assigned to");
        ccui::link(ui, "@jonas");

        ccui::HoverCardOptions card{};
        card.width = 300;
        if (auto hover = ccui::hover_card(ui, "grace-card", &card)) {
            cui_box person{};
            person.gap = 12;
            person.align = CUI_ALIGN_START;
            {
                auto person_scope = ccui::row(ui, person);

                ccui::AvatarOptions avatar{};
                avatar.size = 44;
                avatar.status = "online";
                ccui::avatar(ui, "Jonas Berg", &avatar);

                cui_box details{};
                details.gap = 4;
                details.width = CUI_FILL;
                {
                    auto details_scope = ccui::column(ui, details);

                    ccui::TextOptions name{};
                    name.font = CUI_FONT_MEDIUM;
                    ccui::text(ui, "Jonas Berg", &name);

                    ccui::TextOptions bio{};
                    bio.size = 13;
                    bio.color = CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, "Engineer on the rendering team. Joined March 2024.", &bio);

                    cui_box reply_row{};
                    reply_row.gap = 6;
                    reply_row.pad_top = 4;
                    reply_row.wrap = true;
                    {
                        auto reply_scope = ccui::row(ui, reply_row);
                        ccui::icon(ui, CUI_ICON_CALENDAR, 12, CUI_COLOR_TEXT_MUTED);

                        ccui::TextOptions reply{};
                        reply.size = 12;
                        reply.color = CUI_COLOR_TEXT_MUTED;
                        ccui::text(ui, "Usually replies within an hour", &reply);
                    }
                }
            }
        }

        ccui::text(ui, "and due Friday.");
    }

    section(ui, "Confirm popover", "Ask right where the action is.");
    cui_box confirm_row{};
    confirm_row.gap = 12;
    confirm_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, confirm_row);

        ccui::ButtonOptions branch{};
        branch.icon = CUI_ICON_TRASH_2;
        if (ccui::button(ui, "Delete branch", &branch)) ccui::popover_open(ui, "confirm-delete");

        ccui::ConfirmPopoverOptions confirm{};
        confirm.title = "Delete feature/grid?";
        confirm.description = "The branch and its 12 commits are removed from the remote.";
        confirm.confirm_label = "Delete branch";
        confirm.danger = true;
        if (ccui::confirm_popover(ui, "confirm-delete", &confirm)) ++deleted;

        if (deleted) ccui::muted(ui, "Branch deleted");
    }

    section(ui, "Expandable text", "Long text clamps to a few lines with a fade.");
    ccui::ExpandableTextOptions expand{};
    expand.lines = 2;
    ccui::expandable_text(
        ui, "about",
        "CUI is a component library for C. It draws everything itself, so an app looks the same "
        "on Windows, macOS and Linux, and it ships the parts most apps need: inputs, pickers, "
        "menus, dialogs, tables, charts and a command palette. Every component supports the "
        "keyboard, light and dark themes and reduced motion. The core is plain C99 with no "
        "dependencies, and it renders through OpenGL or a built-in software rasterizer, so it "
        "also runs in virtual machines and over remote desktop.",
        &expand);

    section(ui, "Expandable cards", "A header that opens a body with a spring.");
    cui_box cards{};
    cards.gap = 10;
    {
        auto cards_scope = ccui::column(ui, cards);

        ccui::ExpandableCardOptions billing{};
        billing.description = "Pro plan, renews on December 1";
        billing.icon = CUI_ICON_CREDIT_CARD;
        billing.badge = "Active";
        billing.badge_tone = CUI_TONE_SUCCESS;
        if (auto billing_card = ccui::expandable_card(ui, "Billing", card_one, &billing)) {
            /* plain label and value pairs: a card inside the card would only add edges */
            cui_box figures{};
            figures.gap = 40;
            figures.wrap = true;
            {
                auto figures_scope = ccui::row(ui, figures);

                cui_box month_box{};
                month_box.gap = 2;
                {
                    auto month_scope = ccui::column(ui, month_box);
                    ccui::muted(ui, "This month");
                    ccui::TextOptions amount{};
                    amount.font = CUI_FONT_DISPLAY;
                    amount.size = 22;
                    amount.tabular = true;
                    ccui::text(ui, "$84.00", &amount);
                }

                cui_box seats_box{};
                seats_box.gap = 2;
                {
                    auto seats_scope = ccui::column(ui, seats_box);
                    ccui::muted(ui, "Seats");
                    ccui::TextOptions seats{};
                    seats.font = CUI_FONT_DISPLAY;
                    seats.size = 22;
                    seats.tabular = true;
                    ccui::text(ui, "7 of 10", &seats);
                }
            }

            cui_box actions{};
            actions.gap = 8;
            actions.wrap = true;
            {
                auto actions_scope = ccui::row(ui, actions);
                ccui::ButtonOptions change{};
                change.size = CUI_SIZE_SM;
                ccui::button(ui, "Change plan", &change);

                ccui::ButtonOptions invoices{};
                invoices.size = CUI_SIZE_SM;
                invoices.variant = CUI_BUTTON_GHOST;
                ccui::button(ui, "Invoices", &invoices);
            }
        }

        ccui::ExpandableCardOptions security{};
        security.description = "Two-factor authentication is on";
        security.icon = CUI_ICON_SHIELD;
        if (auto security_card = ccui::expandable_card(ui, "Security", card_two, &security)) {
            ccui::TextOptions text{};
            text.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui, "Recovery codes were generated 3 months ago.", &text);
        }
    }

    section(ui, "Countdown", "Digits roll as the time passes.");
    {
        static double target = 0;
        if (target == 0) target = ccui::time(ui) + 2 * 86400 + 5 * 3600 + 42 * 60 + 18;
        cui_box countdown_row{};
        countdown_row.gap = 24;
        countdown_row.align = CUI_ALIGN_CENTER;
        {
            auto row_scope = ccui::row(ui, countdown_row);
            ccui::countdown(ui, "launch", target - ccui::time(ui));

            ccui::CountdownOptions sale{};
            sale.compact = true;
            sale.hide_days = true;
            ccui::countdown(ui, "sale", target - ccui::time(ui) - 86400 * 2, &sale);
        }
    }

    section(ui, "Onboarding checklist", "Progress, with the next step open.");
    cui_box checklist_box{};
    checklist_box.width = CUI_PX(460);
    {
        auto box_scope = ccui::box(ui, checklist_box);
        ccui::ChecklistOptions list{};
        list.title = "Set up your workspace";
        const int next = ccui::checklist(ui, "onboarding", steps, 4, &list);
        if (next >= 0) {
            steps[next].done = true;
            ccui::ToastOptions toast{};
            toast.tone = CUI_TONE_SUCCESS;
            ccui::toast(ui, steps[next].title, &toast);
        }
    }

    section(ui, "Undo toast", "A draining line shows how long Undo stays.");
    ccui::ButtonOptions archive{};
    archive.icon = CUI_ICON_ARCHIVE;
    if (ccui::button(ui, "Archive 3 conversations", &archive)) {
        ccui::ToastOptions toast{};
        toast.action = "Undo";
        toast.show_timer = true;
        ccui::toast(ui, "3 conversations archived", &toast);
    }

    section(ui, "Veil",
            "Covers a picture, a secret or a spoiler with moving dots, and dissolves when "
            "clicked.");
    {
        static bool photo = false;
        static bool key = false;
        static bool spoiler = false;

        cui_box veil_column{};
        veil_column.gap = 12;
        veil_column.pad = 12;
        veil_column.bg = CUI_COLOR_SURFACE;
        veil_column.border = 1;
        veil_column.radius = 16;
        veil_column.width = CUI_FILL;
        veil_column.max_width = 420;
        auto column_scope = ccui::column(ui, veil_column);

        {
            ccui::VeilOptions photo_opts{};
            photo_opts.label = "Sensitive image";
            photo_opts.hint = "Click to show";
            photo_opts.toggle = true;
            photo_opts.radius = 10;
            auto veil_scope = ccui::veil(ui, "photo", photo, photo_opts);

            cui_image_opts picture{};
            picture.width = CUI_PX(234);
            picture.height = CUI_PX(150);
            picture.radius = 10;
            ccui::image(ui, canvas_picture(ui), &picture);
        }

        cui_box secret{};
        secret.dir = CUI_ROW;
        secret.gap = 8;
        secret.align = CUI_ALIGN_CENTER;
        secret.pad = 8;
        secret.pad_x = 10;
        secret.bg = CUI_COLOR_SURFACE_MUTED;
        secret.radius = 10;
        secret.width = CUI_FILL;
        {
            auto secret_scope = ccui::row(ui, secret);

            ccui::TextOptions prefix{};
            prefix.font = CUI_FONT_MONO;
            prefix.size = 12.5f;
            prefix.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui, "sk-live-", &prefix);

            cui_box key_box{};
            key_box.width = CUI_FILL;
            {
                auto key_scope = ccui::box(ui, key_box);

                ccui::VeilOptions key_opts{};
                key_opts.color = CUI_COLOR_SURFACE;
                auto veil_scope = ccui::veil(ui, "key", key, key_opts);

                ccui::TextOptions key_text{};
                key_text.font = CUI_FONT_MONO;
                key_text.size = 12.5f;
                ccui::text(ui, "4f9a82c1e07d55b3a9", &key_text);
            }

            ccui::ButtonOptions reveal{};
            reveal.size = CUI_SIZE_SM;
            if (ccui::button(ui, key ? "Hide" : "Reveal", &reveal)) key = !key;
        }

        cui_box spoiler_row{};
        spoiler_row.gap = 4;
        spoiler_row.wrap = true;
        spoiler_row.align = CUI_ALIGN_CENTER;
        {
            auto spoiler_scope = ccui::row(ui, spoiler_row);
            ccui::text(ui, "Finished it last night. The ending:");

            ccui::VeilOptions spoiler_opts{};
            spoiler_opts.toggle = true;
            spoiler_opts.radius = 4;
            auto veil_scope = ccui::veil(ui, "spoiler", spoiler, spoiler_opts);
            ccui::text(ui, "the keeper was the narrator");
        }
    }
}

/* ---- docs page with a table of contents ---------------------------------- */

void page_reader(ccui::ContextRef ui) {
    static const cui_toc_item toc[] = {
        {"Introduction", "intro", 0},   {"Install", "install", 0},
        {"With CMake", "cmake", 1},     {"Without CMake", "nocmake", 1},
        {"First window", "window", 0},  {"Immediate mode", "imm", 0},
        {"Layout", "layout", 0},        {"Next steps", "next", 0},
    };
    static const char* para =
        "Components are functions. They draw themselves, handle input and return what happened. "
        "Your variables are the source of truth, so there is nothing to keep in sync, and "
        "conditional interface is just an if statement. ";

    cui_box reader_row{};
    reader_row.gap = 28;
    reader_row.align = CUI_ALIGN_START;
    reader_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, reader_row);

        cui_scroll_opts reader{};
        reader.id = "reader";
        reader.height = CUI_PX(560);
        reader.width = CUI_FILL;
        reader.gap = 14;
        reader.fade_edges = true;
        {
            auto scroll_scope = ccui::scroll(ui, reader);
            for (int k = 0; k < 8; ++k) {
                ccui::toc_anchor(ui, toc[k].anchor);
                ccui::heading(ui, toc[k].title, toc[k].level ? 4 : 3);
                for (int p = 0; p < 3; ++p) {
                    auto id = ccui::id_scope(ui, k * 10 + p);
                    ccui::TextOptions text{};
                    text.color = CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, para, &text);
                }
            }
            ccui::gap(ui, 200);
        }

        cui_box toc_column{};
        toc_column.width = CUI_PX(200);
        toc_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, toc_column);
            ccui::TextOptions label{};
            label.size = 12;
            label.font = CUI_FONT_MEDIUM;
            label.color = CUI_COLOR_TEXT_MUTED;
            ccui::text(ui, "On this page", &label);
            ccui::toc(ui, "reader", toc, 8);
        }
    }
}

/* ---- data grid and code --------------------------------------------------- */

struct Person {
    char name[48];
    char email[64];
    const char* team;
    int commits;
    float score;
};

constexpr int kPeople = 2000;
Person people[kPeople];
int order_ix[kPeople];
bool people_sel[kPeople];
cui_table_sort people_sort{};

int cmp_people(const void* a, const void* b) {
    const Person* x = &people[*static_cast<const int*>(a)];
    const Person* y = &people[*static_cast<const int*>(b)];
    int r = 0;
    switch (people_sort.column) {
    case 0: r = std::strcmp(x->name, y->name); break;
    case 2: r = std::strcmp(x->team, y->team); break;
    case 3: r = x->commits - y->commits; break;
    default: r = x->score < y->score ? -1 : x->score > y->score; break;
    }
    return people_sort.descending ? -r : r;
}

void page_grid(ccui::ContextRef ui) {
    static bool init = false;
    static cui_table_sort last_sort = {-1, false};
    static const char* first[] = {"Maya",  "Priya", "Jonas", "Lena",    "Sam",   "Tomas",
                                  "Aiko",  "Daniel", "Rosa", "Omar",    "Elif",  "Ben",
                                  "Nora",  "Kwame", "Hana",  "Felix"};
    static const char* last[] = {"Okafor", "Nair",     "Berg",     "Fischer", "Whitfield",
                                 "Rivera", "Tanaka",   "Mensah",   "Delgado", "Haddad",
                                 "Kaya",   "Carter",   "Lindqvist", "Asante",  "Novak",
                                 "Moreau"};
    static const char* teams[] = {"Engine", "Design", "Platform", "Docs", "Growth"};
    if (!init) {
        for (int k = 0; k < kPeople; ++k) {
            /* a cheap hash, so neighbouring rows do not repeat each other */
            std::uint32_t h = static_cast<std::uint32_t>(k) * 2654435761u;
            h ^= h >> 15;
            h *= 2246822519u;
            h ^= h >> 13;
            const char* fn = first[h % 16];
            const char* ln = last[(h >> 4) % 16];
            std::snprintf(people[k].name, sizeof people[k].name, "%s %s", fn, ln);
            std::snprintf(people[k].email, sizeof people[k].email, "%s.%c%u@cui.dev", fn, ln[0],
                          (h >> 8) % 90 + 10);
            for (char* c = people[k].email; *c; ++c) {
                if (*c >= 'A' && *c <= 'Z') *c += 32;
            }
            people[k].team = teams[(h >> 12) % 5];
            people[k].commits = static_cast<int>((h >> 16) % 1400) + 12;
            people[k].score = static_cast<float>((h >> 3) % 1000) / 10.0f;
            order_ix[k] = k;
        }
        people_sort.column = 3;
        people_sort.descending = true;
        init = true;
    }
    if (people_sort.column != last_sort.column ||
        people_sort.descending != last_sort.descending) {
        std::qsort(order_ix, kPeople, sizeof(int), cmp_people);
        last_sort = people_sort;
    }

    static const char* const team_opts[] = {"Engine", "Design", "Platform", "Docs", "Growth"};
    static const char* const status_opts[] = {"Active", "Away", "Invited"};
    static const char* const role_opts[] = {"Owner", "Admin", "Member"};
    static const cui_filter_field fields[] = {
        {"Team", CUI_ICON_USERS, team_opts, 5},
        {"Status", CUI_ICON_CIRCLE_DOT, status_opts, 3},
        {"Role", CUI_ICON_KEY_ROUND, role_opts, 3},
    };
    static std::uint32_t filters[3] = {1u << 0 | 1u << 2, 0, 0};
    static char search[64] = {};

    section(ui, "Filter bar", "Chips for active filters, values in a list, and a search.");
    ccui::filter_bar(ui, "filters", fields, 3, filters, search, sizeof search);

    section(ui, "Data grid",
            "2,000 rows, virtualized. Sort, resize columns, select with Shift and Ctrl, edit names "
            "with a double click.");
    static const cui_grid_column cols[] = {
        {"Name", 200, CUI_TEXT_LEFT, true},    {"Email", 196, CUI_TEXT_LEFT, false},
        {"Team", 110, CUI_TEXT_LEFT, true},   {"Commits", 96, CUI_TEXT_RIGHT, true},
        {"Score", 130, CUI_TEXT_RIGHT, true},
    };
    int selected_count = 0;
    for (int k = 0; k < kPeople; ++k) selected_count += people_sel[k] ? 1 : 0;
    int first_row = 0;
    int last_row = 0;
    ccui::GridOptions grid_opts{};
    grid_opts.height = CUI_PX(420);
    grid_opts.selected = people_sel;
    grid_opts.sort = &people_sort;
    if (auto grid = ccui::data_grid(ui, "people", cols, 5, kPeople, first_row, last_row,
                                    &grid_opts)) {
        for (int r = first_row; r < last_row; ++r) {
            Person* p = &people[order_ix[r]];
            ccui::data_grid_row(ui, r);

            ccui::data_grid_cell(ui);
            ccui::AvatarOptions avatar{};
            avatar.size = 24;
            ccui::avatar(ui, p->name, &avatar);
            ccui::data_grid_edit(ui, p->name, sizeof p->name);

            ccui::data_grid_cell_text(ui, p->email);

            ccui::data_grid_cell(ui);
            ccui::badge(ui, p->team);
            {
                char count[16];
                std::snprintf(count, sizeof count, "%d", p->commits);
                ccui::data_grid_cell_text(ui, count);
            }

            ccui::data_grid_cell(ui);
            ccui::ProgressOptions bar{};
            bar.width = CUI_PX(70);
            bar.height = 5;
            ccui::progress(ui, p->score / 100, &bar);
            {
                char score[16];
                std::snprintf(score, sizeof score, "%.1f", static_cast<double>(p->score));
                ccui::TextOptions text{};
                text.tabular = true;
                text.size = 13;
                text.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui, score, &text);
            }
        }
    }
    ccui::muted(ui, selected_count ? "Rows selected. Press Esc to clear."
                                   : "Click a row, Shift+click to select a range, Ctrl+A for all.");

    section(ui, "Tree table", "Tree cells inside a table: disclosure, indentation, totals.");
    {
        static bool open_src = true;
        static bool open_ui = false;
        cui_table_column columns[3] = {
            {"Name", CUI_FILL, CUI_TEXT_LEFT, false},
            {"Files", CUI_PX(80), CUI_TEXT_RIGHT, false},
            {"Size", CUI_PX(100), CUI_TEXT_RIGHT, false},
        };
        if (auto table = ccui::table(ui, "tree", columns, 3)) {
            ccui::table_row(ui, false);
            ccui::table_cell(ui);
            ccui::tree_cell(ui, "src", 0, true, &open_src, CUI_ICON_FOLDER);
            ccui::table_cell_text(ui, "42");
            ccui::table_cell_text(ui, "1.2 MB");
            if (open_src) {
                ccui::table_row(ui, false);
                ccui::table_cell(ui);
                ccui::tree_cell(ui, "ui", 1, true, &open_ui, CUI_ICON_FOLDER);
                ccui::table_cell_text(ui, "18");
                ccui::table_cell_text(ui, "640 KB");
                if (open_ui) {
                    ccui::table_row(ui, false);
                    ccui::table_cell(ui);
                    ccui::tree_cell(ui, "button.c", 2, false, nullptr, CUI_ICON_FILE);
                    ccui::table_cell_text(ui, "1");
                    ccui::table_cell_text(ui, "24 KB");
                }
                ccui::table_row(ui, false);
                ccui::table_cell(ui);
                ccui::tree_cell(ui, "main.c", 1, false, nullptr, CUI_ICON_FILE);
                ccui::table_cell_text(ui, "1");
                ccui::table_cell_text(ui, "8 KB");
            }
            ccui::table_row(ui, false);
            ccui::table_cell(ui);
            ccui::tree_cell(ui, "README.md", 0, false, nullptr, CUI_ICON_FILE_TEXT);
            ccui::table_cell_text(ui, "1");
            ccui::table_cell_text(ui, "12 KB");
        }
    }
}

void page_code(ccui::ContextRef ui) {
    section(ui, "Code block",
            "Highlighting for C, C++, JavaScript, TypeScript, Python, Rust, Go, JSON and shell.");
    ccui::CodeOptions sample{};
    sample.lang = "c";
    sample.title = "counter.c";
    sample.line_numbers = true;
    sample.highlight_from = 7;
    ccui::code_block(
        ui, "c-sample",
        "#include <cui/cui.h>\n"
        "\n"
        "/* A counter with a button */\n"
        "static int clicks = 0;\n"
        "\n"
        "void frame(cui_ctx *ui) {\n"
        "    if (cui_button(ui, \"Click me\", .variant = CUI_BUTTON_PRIMARY)) clicks++;\n"
        "    cui_textf(ui, \"Clicked %d times\", clicks);\n"
        "    float ratio = clicks / 10.0f;   // grows with each click\n"
        "}\n",
        &sample);

    cui_box code_row{};
    code_row.gap = 16;
    code_row.align = CUI_ALIGN_START;
    code_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, code_row);

        cui_box python_box{};
        python_box.width = CUI_GROW(1);
        {
            auto box_scope = ccui::box(ui, python_box);
            ccui::CodeOptions python{};
            python.lang = "python";
            python.title = "fib.py";
            ccui::code_block(ui, "py",
                             "def fib(n: int) -> int:\n"
                             "    # the slow way, on purpose\n"
                             "    if n < 2:\n"
                             "        return n\n"
                             "    return fib(n - 1) + fib(n - 2)\n"
                             "\n"
                             "print([fib(k) for k in range(10)])\n",
                             &python);
        }

        cui_box shell_box{};
        shell_box.width = CUI_GROW(1);
        {
            auto box_scope = ccui::box(ui, shell_box);
            ccui::CodeOptions shell{};
            shell.lang = "shell";
            ccui::code_block(ui, "sh",
                             "git clone https://github.com/yappologistic/CUI.git\n"
                             "cmake -S CUI -B build\n"
                             "cmake --build build\n"
                             "./build/examples/gallery  # run it\n",
                             &shell);
        }
    }

    section(ui, "JSON viewer", "Collapsible, with counts. Click a brace to fold it.");
    ccui::JsonOptions json{};
    json.expand_depth = 2;
    ccui::json_view(ui, "json",
                    "{\"name\": \"cui\", \"version\": \"1.1.0\", \"private\": false, "
                    "\"downloads\": 128400,\n"
                    " \"platforms\": [\"windows\", \"macos\", \"linux\"],\n"
                    " \"renderer\": {\"backend\": \"opengl\", \"fallback\": \"software\", \"vsync\": "
                    "true, \"msaa\": null},\n"
                    " \"authors\": [{\"name\": \"Maya\", \"commits\": 412}, {\"name\": \"Jonas\", "
                    "\"commits\": 388}]}",
                    &json);
    ccui::json_view(ui, "broken", "{\"ok\": true, \"oops\": [1, 2,}");
}

/* ---- conversation and media ------------------------------------------------ */

void make_scene(unsigned char* px, int w, int h, bool color) {
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float fx = static_cast<float>(x) / w;
            const float fy = static_cast<float>(y) / h;
            float r = 0.56f + fy * 0.34f;
            float g = 0.72f + fy * 0.2f;
            float b = 0.88f + fy * 0.06f; /* clear daytime sky */
            const float sun = (fx - 0.72f) * (fx - 0.72f) * 15.4f +
                              (fy - 0.24f) * (fy - 0.24f) * 6.0f; /* round at a 1.6 aspect */
            if (sun < 0.024f) {
                r = 1.0f;
                g = 0.97f;
                b = 0.86f;
            }
            const float m1 =
                0.5f + 0.1f * std::sin(fx * 6.0f + 0.6f) + 0.03f * std::sin(fx * 23.0f);
            const float m2 =
                0.68f + 0.06f * std::sin(fx * 4.0f + 2.1f) + 0.02f * std::sin(fx * 31.0f);
            if (fy > m1) { /* far hills in haze */
                r = 0.5f;
                g = 0.6f;
                b = 0.62f - fy * 0.08f;
            }
            if (fy > m2) { /* near fields */
                r = 0.3f - (fy - m2) * 0.2f;
                g = 0.45f - (fy - m2) * 0.25f;
                b = 0.3f;
            }
            if (!color) {
                float l = r * 0.3f + g * 0.59f + b * 0.11f;
                l = l * 0.85f + 0.05f;
                r = g = b = l;
            }
            unsigned char* p = px + (y * w + x) * 4;
            p[0] = static_cast<unsigned char>(std::fminf(1, std::fmaxf(0, r)) * 255);
            p[1] = static_cast<unsigned char>(std::fminf(1, std::fmaxf(0, g)) * 255);
            p[2] = static_cast<unsigned char>(std::fminf(1, std::fmaxf(0, b)) * 255);
            p[3] = 255;
        }
    }
}

struct CompareTextures {
    ccui::Texture before;
    ccui::Texture after;
};

void page_social(ccui::ContextRef ui) {
    static int likes[3] = {12, 3, 0};
    static bool liked[3] = {true, false, false};
    static int slide = 1;
    static float split = 0.45f;
    static int deck = 0;
    static double revenue = 48210;
    static const cui_presence_user who[] = {
        {"Maya Okafor", {0x7c, 0x5c, 0xff, 255}, 0, false},
        {"Jonas Berg", {0x22, 0xc5, 0x8b, 255}, 0, false},
        {"Priya Nair", {0xf5, 0x9e, 0x0b, 255}, 0, false},
        {"Lena Fischer", {0x38, 0xbd, 0xf8, 255}, 0, true},
        {"Aiko Tanaka", {0xec, 0x48, 0x99, 255}, 0, false},
        {"Daniel Mensah", {0x10, 0xb9, 0x81, 255}, 0, false},
        {"Rosa Delgado", {0xa8, 0x55, 0xf7, 255}, 0, false},
    };

    /* textures belong to one context, so they live in its state store; they are
     * freed with the state, a few seconds after the page is left, and made
     * again on the way back */
    CompareTextures& textures =
        ccui::state<CompareTextures>(ui, ccui::make_id(ui, "cmp-textures"));
    if (!textures.before) {
        static unsigned char grayscale[640 * 400 * 4];
        static unsigned char color[640 * 400 * 4];
        make_scene(grayscale, 640, 400, false);
        make_scene(color, 640, 400, true);
        textures.before = ccui::Texture(ui, 640, 400, grayscale);
        textures.after = ccui::Texture(ui, 640, 400, color);
    }
    const cui_texture before = textures.before.get();
    const cui_texture after = textures.after.get();

    cui_box social_row{};
    social_row.gap = 24;
    social_row.align = CUI_ALIGN_START;
    social_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, social_row);

        cui_box chat_column{};
        chat_column.width = CUI_GROW(1);
        chat_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, chat_column);
            section(ui, "Chat", "Grouped bubbles, read receipts and a typing indicator.");

            cui_card_opts chat_card{};
            chat_card.gap = 0;
            chat_card.pad = 16;
            {
                auto card_scope = ccui::card(ui, chat_card);
                ccui::chat_divider(ui, "Today");

                ccui::ChatOptions first{};
                first.author = "Jonas Berg";
                first.time = "9:41";
                first.last_in_group = false;
                ccui::chat_message(ui, "Did the data grid make it into 1.1?", &first);

                ccui::ChatOptions second{};
                second.author = "Jonas Berg";
                second.grouped = true;
                second.last_in_group = true;
                ccui::chat_message(ui, "I need it for the billing page.", &second);

                ccui::ChatOptions third{};
                third.mine = true;
                ccui::chat_message(ui, "It did. 2,000 rows scroll at 60 fps on my laptop.", &third);

                ccui::ChatOptions fourth{};
                fourth.mine = true;
                fourth.grouped = true;
                fourth.last_in_group = true;
                fourth.status = "Read";
                fourth.time = "9:43";
                ccui::chat_message(
                    ui, "Shift and Ctrl clicks select like a spreadsheet.", &fourth);

                ccui::typing_indicator(ui, "Jonas");
            }
        }

        cui_box comments_column{};
        comments_column.width = CUI_GROW(1);
        comments_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, comments_column);
            section(ui, "Comments", "Threads with replies, likes and badges.");

            cui_card_opts comments_card{};
            comments_card.gap = 4;
            comments_card.pad = 14;
            {
                auto card_scope = ccui::card(ui, comments_card);

                ccui::CommentOptions first{};
                first.time = "2h";
                first.likes = &likes[0];
                first.liked = &liked[0];
                first.badge = "Author";
                ccui::comment(ui, "c1", "Tomas Rivera",
                              "The new numbers match the staging run. I would still test the "
                              "import on a large file before Friday.",
                              &first);

                ccui::CommentOptions second{};
                second.time = "1h";
                second.depth = 1;
                second.likes = &likes[1];
                second.liked = &liked[1];
                ccui::comment(ui, "c2", "Priya Nair",
                              "Agreed. I have a 2 GB export we can use.", &second);

                ccui::CommentOptions third{};
                third.time = "40m";
                third.depth = 1;
                third.likes = &likes[2];
                third.liked = &liked[2];
                third.edited = true;
                ccui::comment(ui, "c3", "Maya Okafor", "Scheduled it for 3 pm.", &third);
            }
        }
    }

    section(ui, "Presence", "Who is here now. Hover to spread them out.");
    cui_box presence_row{};
    presence_row.gap = 24;
    presence_row.align = CUI_ALIGN_CENTER;
    {
        auto row_scope = ccui::row(ui, presence_row);
        ccui::presence(ui, "here", who, 7, 5, 30);

        ccui::CounterOptions counter{};
        counter.format = "$%.0f";
        counter.size = 34;
        counter.group_thousands = true;
        ccui::counter(ui, "rev", revenue, &counter);

        ccui::ButtonOptions sale{};
        sale.size = CUI_SIZE_SM;
        sale.icon = CUI_ICON_PLUS;
        if (ccui::button(ui, "Add a sale", &sale)) revenue += 1287;
    }

    section(ui, "Ticker", "A continuous strip of figures. It pauses under the pointer.");
    static const cui_ticker_item ticker_items[] = {
        {"Revenue", "$48.2k", 6.9f, false},      {"Active users", "12,408", 3.1f, false},
        {"Churn", "1.7%", -0.6f, true},          {"Latency", "182 ms", -8.4f, true},
        {"Builds", "1,204", 12.0f, false},       {"Uptime", "99.98%", 0.0f, false},
    };
    ccui::ticker(ui, "tick", ticker_items, 6);

    section(ui, "Carousel", "Drag, flick, scroll sideways or use the arrows and dots.");
    {
        ccui::CarouselOptions tour{};
        tour.height = 200;
        tour.auto_advance = 6;
        auto carousel = ccui::carousel(ui, "tour", 4, slide, &tour);

        static const char* titles[] = {"Faster exports", "ARM64 runners", "Shortcuts everywhere",
                                        "Smaller downloads"};
        static const char* descriptions[] = {
            "A 900 file project now exports in 40 seconds, down from four minutes.",
            "Linux and macOS jobs can run on ARM64 machines in every plan.",
            "Every action in the editor has a key, listed under Help, Shortcuts.",
            "The desktop app is 38 MB lighter after dropping the bundled browser."};
        static const unsigned tops[] = {0x1f2a37, 0x0f3d3e, 0x3a2e22, 0x2b2f3a};
        for (int k = 0; k < 4; ++k) {
            auto slide_scope = ccui::carousel_slide(ui);

            cui_box cover{};
            cover.width = CUI_FILL;
            cover.height = CUI_FILL;
            cover.bg = CUI_RGB(tops[k]);
            cover.radius = 16;
            cover.pad = 28;
            cover.gap = 8;
            cover.justify = CUI_JUSTIFY_END;
            {
                auto box_scope = ccui::box(ui, cover);

                ccui::TextOptions title{};
                title.font = CUI_FONT_DISPLAY;
                title.size = 24;
                title.color = CUI_RGB(0xffffff);
                ccui::text(ui, titles[k], &title);

                ccui::TextOptions description{};
                description.color = CUI_RGBA(0xffffffc0);
                ccui::text(ui, descriptions[k], &description);
            }
        }
    }

    static cui_image_view view{};
    static cui_rect crop{};
    cui_box media_row{};
    media_row.gap = 24;
    media_row.align = CUI_ALIGN_START;
    media_row.width = CUI_FILL;
    media_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, media_row);

        cui_box viewer_column{};
        viewer_column.width = CUI_GROW(3);
        viewer_column.min_width = 280;
        viewer_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, viewer_column);
            section(ui, "Image viewer",
                    "Wheel to zoom around the pointer, drag to pan, double-click for 100%.");
            ccui::ImageViewerOptions viewer{};
            viewer.height = CUI_PX(260);
            ccui::image_viewer(ui, "viewer", after, 640, 400, view, &viewer);
        }

        cui_box cropper_column{};
        cropper_column.width = CUI_GROW(2);
        cropper_column.min_width = 240;
        cropper_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, cropper_column);
            section(ui, "Cropper", "Drag the corners; the square keeps its shape.");
            ccui::CropperOptions cropper{};
            cropper.aspect = 1;
            cropper.height = CUI_PX(260);
            ccui::cropper(ui, "cropper", after, 640, 400, crop, &cropper);
        }
    }

    cui_box compare_row{};
    compare_row.gap = 24;
    compare_row.align = CUI_ALIGN_START;
    compare_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, compare_row);

        cui_box compare_column{};
        compare_column.width = CUI_GROW(1);
        compare_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, compare_column);
            section(ui, "Before and after", "Drag the divider.");
            ccui::CompareOptions compare{};
            compare.height = 230;
            compare.aspect = 640.0f / 400.0f;
            ccui::image_compare(ui, "cmp", before, after, split, &compare);
        }

        cui_box deck_column{};
        deck_column.width = CUI_GROW(1);
        deck_column.gap = 10;
        deck_column.align = CUI_ALIGN_CENTER;
        {
            auto column_scope = ccui::column(ui, deck_column);
            section(ui, "Card stack", "Flick the top card away, left or right.");

            static const char* names[] = {"Kyoto", "Lisbon", "Reykjavik", "Oaxaca", "Hanoi"};
            static const unsigned colors[] = {0xc8553d, 0x2d3047, 0x5b8e7d, 0xb7791f, 0x1f3a5f};
            ccui::CardStackOptions stack{};
            stack.width = CUI_PX(260);
            stack.height = 200;
            auto cards = ccui::card_stack(ui, "deck", 3, &stack);
            for (int k = 0; k < 3; ++k) {
                const int index = (deck + k) % 5;
                auto item = ccui::card_stack_item(ui, k);

                cui_box card{};
                card.width = CUI_FILL;
                card.height = CUI_FILL;
                card.bg = CUI_RGB(colors[index]);
                card.radius = 25;
                card.pad = 20;
                card.justify = CUI_JUSTIFY_END;
                card.gap = 4;
                {
                    auto box_scope = ccui::box(ui, card);

                    ccui::TextOptions name{};
                    name.font = CUI_FONT_DISPLAY;
                    name.size = 22;
                    name.color = CUI_RGB(0xffffff);
                    ccui::text(ui, names[index], &name);

                    ccui::TextOptions hint{};
                    hint.size = 13;
                    hint.font = CUI_FONT_MEDIUM;
                    hint.color = CUI_RGBA(0xfffffff0);
                    ccui::text(ui, "Swipe right to save", &hint);
                }
            }
            const int direction = cards.end();
            if (direction) {
                deck = (deck + 1) % 5;
                ccui::toast(ui, direction > 0 ? "Saved" : "Skipped");
            }
        }
    }
}

/* ---- planning ------------------------------------------------------------ */

struct KbCard {
    int id;
    const char* title;
    const char* tag;
    const char* who;
    cui_tone tone;
    int comments;
    int files;
    float progress;
};

KbCard kb_cards[] = {
    {1, "Audit the color tokens for contrast", "Design", "Maya Okafor", CUI_TONE_VIOLET, 3, 0, 0},
    {2, "Virtualize the activity feed", "Perf", "Jonas Berg", CUI_TONE_TEAL, 1, 2, 0},
    {3, "Dark mode screenshots for docs", "Docs", "Aiko Tanaka", CUI_TONE_ROSE, 0, 4, 0},
    {4, "Keyboard nav in the date range picker", "A11y", "Priya Nair", CUI_TONE_INFO, 5, 0, 0.6f},
    {5, "IME composition on Windows", "Platform", "Daniel Mensah", CUI_TONE_WARNING, 2, 1, 0.3f},
    {6, "Spring presets", "Motion", "Rosa Delgado", CUI_TONE_VIOLET, 4, 0, 1.0f},
    {7, "Glyph atlas eviction", "Perf", "Lena Fischer", CUI_TONE_TEAL, 0, 0, 1.0f},
    {8, "Retina screenshots", "Docs", "Aiko Tanaka", CUI_TONE_ROSE, 1, 3, 1.0f},
};
int kb_cols[4][8] = {{1, 2, 3}, {4, 5}, {6}, {7, 8}};
int kb_len[4] = {3, 2, 1, 2};

KbCard* kb_find(int id) {
    for (std::size_t k = 0; k < sizeof kb_cards / sizeof kb_cards[0]; ++k) {
        if (kb_cards[k].id == id) return &kb_cards[k];
    }
    return nullptr;
}

void kb_apply(const cui_kanban_move& move) {
    int* from = kb_cols[move.from_column];
    int* to = kb_cols[move.to_column];
    int at = -1;
    for (int k = 0; k < kb_len[move.from_column]; ++k) {
        if (from[k] == move.card) at = k;
    }
    if (at < 0 || (move.to_column != move.from_column && kb_len[move.to_column] >= 8)) return;
    for (int k = at; k < kb_len[move.from_column] - 1; ++k) from[k] = from[k + 1];
    --kb_len[move.from_column];
    const int index = move.to_index < 0 ? 0
                      : move.to_index > kb_len[move.to_column] ? kb_len[move.to_column]
                                                               : move.to_index;
    for (int k = kb_len[move.to_column]; k > index; --k) to[k] = to[k - 1];
    to[index] = move.card;
    ++kb_len[move.to_column];
}

void page_planning(ccui::ContextRef ui) {
    static const char* column_names[4] = {"Backlog", "In progress", "Review", "Done"};
    static const unsigned column_dots[4] = {0x94a3b8, 0x3b82f6, 0xf59e0b, 0x22c55e};

    section(ui, "Kanban",
            "Drag cards within and between columns. Columns can carry a work-in-progress limit.");
    {
        auto board = ccui::kanban(ui, "board");
        for (int c = 0; c < 4; ++c) {
            ccui::KanbanColumnOptions column{};
            column.dot = CUI_RGB(column_dots[c]);
            column.limit = c == 1 ? 3 : 0;
            column.width = 264;
            auto column_scope = ccui::kanban_column(ui, column_names[c], kb_len[c], &column);
            if (column_scope) {
                ccui::ToastOptions toast{};
                toast.description = column_names[c];
                ccui::toast(ui, "New card", &toast);
            }

            for (int k = 0; k < kb_len[c]; ++k) {
                KbCard* card = kb_find(kb_cols[c][k]);
                if (!card) continue;

                auto card_scope = ccui::kanban_card(ui, card->id);
                if (card_scope) ccui::toast(ui, card->title);

                ccui::BadgeOptions badge{};
                badge.tone = card->tone;
                badge.size = CUI_SIZE_SM;
                ccui::badge(ui, card->tag, &badge);

                ccui::TextOptions title{};
                title.font = CUI_FONT_MEDIUM;
                title.size = 13.5f;
                title.line_height = 1.35f;
                ccui::text(ui, card->title, &title);

                if (card->progress > 0 && card->progress < 1) {
                    ccui::ProgressOptions bar{};
                    bar.height = 4;
                    ccui::progress(ui, card->progress, &bar);
                }

                cui_box footer{};
                footer.gap = 10;
                footer.align = CUI_ALIGN_CENTER;
                footer.width = CUI_FILL;
                {
                    auto footer_scope = ccui::row(ui, footer);

                    ccui::AvatarOptions avatar{};
                    avatar.size = 22;
                    ccui::avatar(ui, card->who, &avatar);

                    ccui::spacer(ui);

                    static const char* counts[] = {"0", "1", "2", "3", "4",
                                                    "5", "6", "7", "8", "9"};
                    if (card->files) {
                        ccui::icon(ui, CUI_ICON_PAPERCLIP, 12, CUI_COLOR_TEXT_MUTED);
                        ccui::TextOptions files{};
                        files.size = 12;
                        files.color = CUI_COLOR_TEXT_MUTED;
                        ccui::text(ui, counts[card->files % 10], &files);
                    }
                    if (card->comments) {
                        ccui::icon(ui, CUI_ICON_MESSAGE_SQUARE, 12, CUI_COLOR_TEXT_MUTED);
                        ccui::TextOptions comments{};
                        comments.size = 12;
                        comments.color = CUI_COLOR_TEXT_MUTED;
                        ccui::text(ui, counts[card->comments % 10], &comments);
                    }
                    if (card->progress >= 1) {
                        ccui::icon(ui, CUI_ICON_CIRCLE_CHECK, 14, CUI_COLOR_SUCCESS);
                    }
                }
            }
        }

        cui_kanban_move move{};
        if (board.end(&move)) kb_apply(move);
    }

    section(ui, "Week calendar",
            "Drag events to move them in 15 minute steps, or pull the bottom edge to resize.");
    static cui_cal_event events[] = {
        {"Standup", "Zoom", 0, 9.5f, 9.75f, CUI_TONE_INFO},
        {"Design review", "Room 2", 0, 11, 12.5f, CUI_TONE_VIOLET},
        {"Lunch with Maya", nullptr, 1, 12.5f, 13.5f, CUI_TONE_SUCCESS},
        {"Standup", "Zoom", 1, 9.5f, 9.75f, CUI_TONE_INFO},
        {"Release planning", "Room 1", 2, 10, 11.5f, CUI_TONE_WARNING},
        {"1:1 Jonas", nullptr, 2, 10.5f, 11, CUI_TONE_ROSE},
        {"Focus time", "No meetings", 2, 14, 17, CUI_TONE_TEAL},
        {"Standup", "Zoom", 3, 9.5f, 9.75f, CUI_TONE_INFO},
        {"Customer call", "Northlight", 3, 15, 16, CUI_TONE_DANGER},
        {"Demo day", "All hands", 4, 16, 17.5f, CUI_TONE_VIOLET},
        {"Gym", nullptr, 5, 10, 11.5f, CUI_TONE_SUCCESS},
    };
    const cui_date today = ccui::date_today();
    const int today_days = ccui::date_to_days(today);
    const int monday = today_days - ((today_days + 3) % 7 + 7) % 7;
    ccui::WeekOptions week{};
    week.start_hour = 8;
    week.end_hour = 19;
    week.height = CUI_PX(420);
    const int event = ccui::week_calendar(
        ui, "week", ccui::date_from_days(monday), events,
        static_cast<int>(sizeof events / sizeof events[0]), &week);
    if (event >= 0) {
        ccui::ToastOptions toast{};
        toast.description = events[event].detail;
        ccui::toast(ui, events[event].title, &toast);
    }

    section(ui, "Gantt",
            "Drag bars to reschedule, pull either end to change the length. Curves follow "
            "dependencies.");
    static cui_gantt_task tasks[] = {
        /* no tones: each bar takes its state's color, worked out from its progress and today */
        {"Research", "Maya Okafor", 0, 5, 1.0f, CUI_TONE_NEUTRAL, -1, false, CUI_GANTT_AUTO},
        {"Wireframes", "Aiko Tanaka", 4, 10, 1.0f, CUI_TONE_NEUTRAL, 0, false, CUI_GANTT_AUTO},
        {"Design system", "Rosa Delgado", 8, 17, 0.7f, CUI_TONE_NEUTRAL, 1, false, CUI_GANTT_AUTO},
        {"Core engine", "Jonas Berg", 6, 20, 0.55f, CUI_TONE_NEUTRAL, 0, false, CUI_GANTT_AUTO},
        {"Platform backends", "Daniel Mensah", 14, 26, 0.2f, CUI_TONE_NEUTRAL, 3, false,
         CUI_GANTT_AUTO},
        {"Beta", nullptr, 27, 27, 0.0f, CUI_TONE_NEUTRAL, 4, true, CUI_GANTT_AUTO},
        {"Docs and launch", "Priya Nair", 28, 36, 0.0f, CUI_TONE_NEUTRAL, 5, false,
         CUI_GANTT_AUTO},
    };
    const cui_date origin = ccui::date_from_days(monday - 7);
    ccui::GanttOptions gantt{};
    gantt.today = 7 + (today_days - monday);
    const int task = ccui::gantt(ui, "plan", tasks,
                                 static_cast<int>(sizeof tasks / sizeof tasks[0]), origin, 42,
                                 &gantt);
    if (task >= 0) {
        static char duration[32];
        std::snprintf(duration, sizeof duration, "%d days", tasks[task].end - tasks[task].start);
        ccui::ToastOptions toast{};
        toast.description = tasks[task].milestone ? "Milestone" : duration;
        ccui::toast(ui, tasks[task].name, &toast);
    }

    section(ui, "Month calendar",
            "Bars for days off and trips, timed events in time order, +N more when a day is full.");
    static cui_date month{};
    static cui_date picked{};
    const cui_date now = ccui::date_today();
    const int base = ccui::date_to_days(cui_date{now.year, now.month, 1});
    static cui_month_event month_events[12];
    static const char* const titles[12] = {"Standup", "Design review", "Offsite",    "1:1",
                                            "Release", "Planning",      "Customer call", "Lunch",
                                            "Retro",   "Holiday",       "Demo",      "Board meeting"};
    for (int k = 0; k < 12; ++k) {
        const bool span = k == 2 || k == 9;
        month_events[k].title = titles[k];
        month_events[k].start = ccui::date_from_days(base + (k * 5) % 27);
        month_events[k].end =
            span ? ccui::date_from_days(base + (k * 5) % 27 + 2) : cui_date{0, 0, 0};
        month_events[k].time = 9.0f + static_cast<float>(k % 8);
        month_events[k].all_day = span || k == 4;
        month_events[k].tone = static_cast<cui_tone>(1 + k % 8);
    }
    ccui::MonthOptions month_opts{};
    month_opts.selected = &picked;
    const cui_month_result result =
        ccui::month_calendar(ui, "month", month, month_events, 12,
                             &month_opts);
    if (result.event >= 0) {
        ccui::ToastOptions toast{};
        toast.description = "Opened from the month calendar";
        ccui::toast(ui, month_events[result.event].title, &toast);
    }
}

/* ---- more charts --------------------------------------------------------- */

void page_viz(ccui::ContextRef ui) {
    static float traffic[7 * 24];
    static float days[364];
    static bool init = false;
    if (!init) {
        for (int d = 0; d < 7; ++d) {
            for (int h = 0; h < 24; ++h) {
                const float work = (d < 5) ? 1.0f : 0.45f;
                const float busy =
                    std::exp(-std::pow((h - 13.5f) / 4.2f, 2.0f)) * 90.0f * work +
                    std::exp(-std::pow((h - 20.5f) / 2.0f, 2.0f)) * 35.0f;
                traffic[d * 24 + h] = busy + static_cast<float>((d * 31 + h * 17) % 11);
            }
        }
        unsigned s = 7;
        for (int k = 0; k < 364; ++k) {
            s = s * 1103515245u + 12345u;
            const int weekday =
                (k + ((ccui::date_to_days(ccui::date_today()) - 363) % 7 + 10) % 7) % 7;
            const float base =
                (weekday >= 5 ? 0.6f : 3.2f) * (0.6f + 0.4f * std::sin(k / 40.0f) * std::sin(k / 40.0f));
            const float r = static_cast<float>((s >> 16) % 1000) / 1000.0f;
            days[k] = r < 0.18f ? 0.0f : std::floor(base * r * 4);
        }
        init = true;
    }

    static const char* weekdays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    static const char* hours[24] = {"0h",  nullptr, nullptr, "3h",  nullptr, nullptr,
                                    "6h",  nullptr, nullptr, "9h",  nullptr, nullptr,
                                    "12h", nullptr, nullptr, "15h", nullptr, nullptr,
                                    "18h", nullptr, nullptr, "21h", nullptr, nullptr};

    cui_box heat_row{};
    heat_row.gap = 24;
    heat_row.align = CUI_ALIGN_START;
    heat_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, heat_row);

        cui_box heat_column{};
        heat_column.width = CUI_GROW(1);
        heat_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, heat_column);
            section(ui, "Heatmap", "Requests by weekday and hour.");
            cui_card_opts heat_card{};
            heat_card.pad = 18;
            heat_card.width = CUI_FILL;
            {
                auto card_scope = ccui::card(ui, heat_card);
                ccui::HeatmapOptions heat{};
                heat.row_labels = weekdays;
                heat.col_labels = hours;
                heat.format = "%.0f req";
                ccui::heatmap(ui, "traffic", traffic, 7, 24, &heat);
            }
        }
    }

    section(ui, "Calendar heatmap", "A year of activity, one square a day.");
    cui_card_opts calendar_card{};
    calendar_card.pad = 18;
    {
        auto card_scope = ccui::card(ui, calendar_card);
        const cui_date start = ccui::date_from_days(ccui::date_to_days(ccui::date_today()) - 363);
        ccui::CalendarHeatmapOptions heat{};
        heat.unit = "contributions";
        ccui::calendar_heatmap(ui, "activity", start, days, 364, &heat);
    }

    cui_box viz_row{};
    viz_row.gap = 24;
    viz_row.align = CUI_ALIGN_START;
    viz_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, viz_row);

        cui_box treemap_column{};
        treemap_column.width = CUI_GROW(1.3f);
        treemap_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, treemap_column);
            section(ui, "Treemap", "Bundle size by module.");
            static const cui_viz_item modules[] = {
                {"Layout", 55},   {"Text", 42},   {"Draw", 35},   {"Controls", 31}, {"Charts", 23},
                {"Overlays", 19}, {"Platform", 16}, {"Theme", 9}, {"Icons", 7},     {"Grid", 6},
            };
            ccui::TreemapOptions treemap{};
            treemap.height = 280;
            treemap.format = "%.0f KB";
            ccui::treemap(ui, "bundle", modules, 10, &treemap);
        }

        cui_box radar_column{};
        radar_column.width = CUI_GROW(1);
        radar_column.gap = 10;
        radar_column.align = CUI_ALIGN_CENTER;
        {
            auto column_scope = ccui::column(ui, radar_column);
            section(ui, "Radar", "Two releases across six qualities.");
            static const float a[] = {82, 64, 90, 58, 75, 88};
            static const float b[] = {70, 85, 72, 80, 60, 79};
            static const char* axes[] = {"Speed", "Size", "Polish", "Docs", "Platforms", "Tests"};
            cui_series series[2] = {};
            series[0].name = "1.0";
            series[0].values = a;
            series[0].count = 6;
            series[1].name = "1.1";
            series[1].values = b;
            series[1].count = 6;
            ccui::RadarOptions radar{};
            radar.size = 220;
            radar.max = 100;
            ccui::radar_chart(ui, "radar", series, 2, axes, 6, &radar);
        }
    }

    cui_box funnel_row{};
    funnel_row.gap = 24;
    funnel_row.align = CUI_ALIGN_START;
    funnel_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, funnel_row);

        cui_box funnel_column{};
        funnel_column.width = CUI_GROW(1);
        funnel_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, funnel_column);
            section(ui, "Funnel", "Sign up conversion.");
            static const cui_viz_item stages[] = {
                {"Visited", 12840}, {"Signed up", 4210}, {"Activated", 2380}, {"Subscribed", 860}};
            ccui::funnel(ui, "funnel", stages, 4);
        }

        cui_box split_column{};
        split_column.width = CUI_GROW(1);
        split_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, split_column);
            section(ui, "Split bar", "Where the time goes.");
            static const cui_viz_item parts[] = {
                {"Layout", 38}, {"Text", 24}, {"Paint", 21}, {"Input", 9}, {"Other", 8}};
            ccui::SplitBarOptions split{};
            split.format = "%.0f ms";
            ccui::split_bar(ui, "split", parts, 5, &split);

            ccui::gap(ui, 18);
            section(ui, "Waffle", "Platforms of the last 100 installs.");
            static const cui_viz_item platforms[] = {
                {"Windows", 46}, {"macOS", 31}, {"Linux", 23}};
            ccui::WaffleOptions waffle{};
            waffle.cell = 14;
            ccui::waffle(ui, "waffle", platforms, 3, &waffle);
        }
    }

    section(ui, "Sankey", "Where sign ups come from and where they end up.");
    static const char* nodes[] = {"Search", "Social", "Referral", "Sign up",
                                   "Bounced", "Trial", "Paid",     "Churned"};
    static const cui_sankey_link links[] = {
        {0, 3, 420}, {1, 3, 260}, {2, 3, 180}, {0, 4, 300},
        {1, 4, 220}, {3, 5, 860}, {5, 6, 580}, {5, 7, 280},
    };
    cui_card_opts sankey_card{};
    sankey_card.pad = 18;
    sankey_card.width = CUI_FILL;
    {
        auto card_scope = ccui::card(ui, sankey_card);
        ccui::SankeyOptions sankey{};
        sankey.height = 280;
        ccui::sankey(ui, "flow", nodes, 8, links, 8, &sankey);
    }

    cui_box bars_row{};
    bars_row.gap = 24;
    bars_row.align = CUI_ALIGN_START;
    bars_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, bars_row);

        cui_box bars_column{};
        bars_column.width = CUI_GROW(1.4f);
        bars_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, bars_column);
            section(ui, "Bar list",
                    "Ranked, keyed by label: press Shuffle and the rows slide to their new rank.");
            static cui_viz_item pages[] = {
                {"/docs", 4820}, {"/", 3920}, {"/gallery", 2410},
                {"/blog/fast-ui-in-c", 1830}, {"/download", 1210}, {"/pricing", 640}};
            ccui::bar_list(ui, "pages", pages, 6);
            ccui::ButtonOptions shuffle{};
            shuffle.size = CUI_SIZE_SM;
            shuffle.icon = CUI_ICON_SHUFFLE;
            shuffle.variant = CUI_BUTTON_OUTLINE;
            if (ccui::button(ui, "Shuffle", &shuffle)) {
                for (int k = 0; k < 6; ++k) {
                    pages[k].value = static_cast<float>(500 + std::rand() % 5000);
                }
            }
        }

        cui_box rings_column{};
        rings_column.width = CUI_GROW(1);
        rings_column.gap = 10;
        rings_column.align = CUI_ALIGN_CENTER;
        {
            auto column_scope = ccui::column(ui, rings_column);
            section(ui, "Activity rings", "Past one, a ring keeps winding.");
            static const cui_viz_item rings[] = {
                {"Move", 0.82f}, {"Exercise", 1.24f}, {"Stand", 0.58f}};
            ccui::RingsOptions ring_opts{};
            ring_opts.size = 170;
            ring_opts.center = "82%";
            ring_opts.caption = "of goal";
            ccui::activity_rings(ui, "rings", rings, 3, &ring_opts);
        }
    }

    section(ui, "Scatter", "Frame time against node count, sized by draw calls.");
    {
        static cui_vec2 a[40], b[40];
        static float size_a[40], size_b[40];
        static bool points_init = false;
        if (!points_init) {
            for (int k = 0; k < 40; ++k) {
                const float n = 200 + k * 95.0f;
                a[k] = cui_vec2{n, 0.08f + n * 0.00006f +
                                       static_cast<float>((k * 37) % 13) * 0.004f};
                b[k] = cui_vec2{n * 0.9f + 150,
                                0.15f + n * 0.00011f +
                                    static_cast<float>((k * 53) % 17) * 0.006f};
                size_a[k] = static_cast<float>(10 + (k * 7) % 40);
                size_b[k] = static_cast<float>(20 + (k * 11) % 50);
            }
            points_init = true;
        }
        cui_scatter_series series[2] = {};
        series[0].name = "Software";
        series[0].points = a;
        series[0].sizes = size_a;
        series[0].count = 40;
        series[1].name = "OpenGL";
        series[1].points = b;
        series[1].sizes = size_b;
        series[1].count = 40;

        cui_card_opts scatter_card{};
        scatter_card.pad = 18;
        scatter_card.width = CUI_FILL;
        {
            auto card_scope = ccui::card(ui, scatter_card);
            ccui::ScatterOptions scatter{};
            scatter.height = 300;
            scatter.x_label = "Nodes";
            scatter.y_label = "Frame time (ms)";
            scatter.y_format = "%.2f";
            ccui::scatter_chart(ui, "scatter", series, 2, &scatter);
        }

        static const cui_gauge_band bands[] = {{60, CUI_TONE_SUCCESS, "Normal"},
                                               {85, CUI_TONE_WARNING, "Busy"},
                                               {100, CUI_TONE_DANGER, "Overloaded"}};
        cui_card_opts gauges_card{};
        gauges_card.pad = 18;
        gauges_card.width = CUI_FILL;
        gauges_card.dir = CUI_ROW;
        gauges_card.wrap = true;
        gauges_card.gap = 24;
        gauges_card.align = CUI_ALIGN_CENTER;
        {
            auto card_scope = ccui::card(ui, gauges_card);

            ccui::RadialGaugeOptions cpu{};
            cpu.unit = "%";
            cpu.label = "CPU";
            cpu.bands = bands;
            cpu.band_count = 3;
            cpu.size = 180;
            ccui::radial_gauge(ui, "cpu", 64.0f, 0.0f, 100.0f, &cpu);

            ccui::RadialGaugeOptions temperature{};
            temperature.unit = "C";
            temperature.label = "GPU temperature";
            temperature.show_target = true;
            temperature.target = 85;
            temperature.size = 180;
            ccui::radial_gauge(ui, "temp", 71.0f, 20.0f, 100.0f, &temperature);

            ccui::RadialGaugeOptions memory{};
            memory.format = "%.1f";
            memory.unit = "GB";
            memory.label = "Memory";
            memory.style = CUI_GAUGE_RING;
            memory.detail = "of 32 GB";
            memory.size = 150;
            ccui::radial_gauge(ui, "mem", 0.62f * 32, 0.0f, 32.0f, &memory);
        }

        constexpr int kCandles = 2000;
        static cui_candle candles[kCandles];
        static bool candles_init = false;
        if (!candles_init) {
            float price = 64;
            for (int k = 0; k < kCandles; ++k) {
                const float open = price;
                const float close =
                    open * (1 + std::sin(k * 0.37f) * 0.012f + std::cos(k * 0.043f) * 0.008f);
                candles[k] = cui_candle{open, std::fmaxf(open, close) * 1.006f,
                                        std::fminf(open, close) * 0.994f, close,
                                        2000.0f + static_cast<float>((k * 7919) % 900) * 10.0f};
                price = close;
            }
            candles_init = true;
        }

        cui_card_opts price_card{};
        price_card.pad = 18;
        price_card.width = CUI_FILL;
        price_card.gap = 10;
        {
            auto card_scope = ccui::card(ui, price_card);
            ccui::label(ui, "Price, 2,000 periods");
            ccui::CandlestickOptions price_opts{};
            price_opts.height = 280;
            ccui::candlestick(ui, "price", candles, kCandles, &price_opts);
        }
    }
}

/* ---- motion -------------------------------------------------------------- */

void page_motion(ccui::ContextRef ui) {
    static int replay = 0;
    static float peaks[96];
    static float progress = 0.36f;
    static bool wifi = true;
    static bool hotspot = false;
    static bool focus = true;
    static bool airdrop = false;
    static bool dark_tile = true;
    static int tab = 0;
    static cui_now_playing np = {"Low Tide", "Marlow Avenue", 0, {0xc8, 0x55, 0x3d, 255}, 76, 222,
                                 true};

    if (!peaks[0]) {
        for (int k = 0; k < 96; ++k) {
            peaks[k] = 0.18f + 0.8f * std::fabs(std::sin(k * 0.37f) * std::sin(k * 0.11f + 1.3f));
        }
    }

    section(ui, "Text effects",
            "A shimmer for pending work, a typewriter for streamed text, words that settle into "
            "place.");
    cui_card_opts effects_card{};
    effects_card.gap = 18;
    effects_card.pad = 20;
    effects_card.width = CUI_FILL;
    {
        auto card_scope = ccui::card(ui, effects_card);

        cui_box shimmer_row{};
        shimmer_row.gap = 10;
        shimmer_row.align = CUI_ALIGN_CENTER;
        {
            auto row_scope = ccui::row(ui, shimmer_row);
            ccui::LoaderOptions dots{};
            dots.style = CUI_LOADER_DOTS;
            dots.size = 22;
            ccui::loader(ui, &dots);

            ccui::TextFxOptions shimmer{};
            shimmer.size = 15;
            ccui::shimmer_text(ui, "Thinking about your question…", &shimmer);
        }

        {
            auto id = ccui::id_scope(ui, replay);

            ccui::TextFxOptions writer{};
            writer.caret = true;
            writer.size = 15;
            ccui::typewriter(
                ui, "tw",
                "CUI draws a full frame in a fraction of a millisecond, so text can stream in as "
                "fast as it arrives.",
                &writer);

            ccui::TextFxOptions reveal{};
            reveal.size = 20;
            reveal.font = CUI_FONT_DISPLAY;
            ccui::text_reveal(ui, "rv", "The release build finished in 3 minutes 42 seconds.",
                              &reveal);
        }

        cui_box rotate_row{};
        rotate_row.gap = 8;
        rotate_row.align = CUI_ALIGN_CENTER;
        {
            auto row_scope = ccui::row(ui, rotate_row);

            ccui::TextOptions deploying{};
            deploying.font = CUI_FONT_DISPLAY;
            deploying.size = 26;
            ccui::text(ui, "Deploying to", &deploying);

            static const char* words[] = {"staging.", "eu-west.", "us-east.", "all regions."};
            ccui::TextFxOptions rotate{};
            rotate.font = CUI_FONT_DISPLAY;
            rotate.size = 26;
            ccui::word_rotate(ui, "rot", words, 4, 2.2f, &rotate);
        }

        ccui::ButtonOptions replay_button{};
        replay_button.size = CUI_SIZE_SM;
        replay_button.icon = CUI_ICON_ROTATE_CCW;
        replay_button.variant = CUI_BUTTON_OUTLINE;
        if (ccui::button(ui, "Replay", &replay_button)) ++replay;
    }

    section(ui, "Gradient text and spotlight cards",
            "A light follows the pointer across a card and along its edge. A beam marks the one "
            "card that is live.");
    ccui::GradientTextOptions gradient{};
    gradient.font = CUI_FONT_DISPLAY;
    gradient.size = 34;
    gradient.animate = true;
    ccui::gradient_text(ui, "Kiln 2.4", &gradient);

    cui_box spot_row{};
    spot_row.gap = 14;
    spot_row.align = CUI_ALIGN_STRETCH;
    spot_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, spot_row);

        static const char* titles[] = {"Software", "OpenGL 3.3", "Your own"};
        static const char* blurbs[] = {"Plain C into a pixel buffer. No GPU needed.",
                                        "The default on desktop. Deploying now.",
                                        "The core emits triangles; bring any GPU API."};
        for (int k = 0; k < 3; ++k) {
            auto id = ccui::id_scope(ui, k);

            ccui::SpotlightOptions spot{};
            spot.width = CUI_GROW(1);
            spot.beam = k == 1;
            auto spotlight = ccui::spotlight(ui, "spot", &spot);

            ccui::TextOptions title{};
            title.font = CUI_FONT_MEDIUM;
            title.size = 15;
            ccui::text(ui, titles[k], &title);

            ccui::TextOptions blurb{};
            blurb.size = 13;
            blurb.color = CUI_COLOR_TEXT_SECONDARY;
            ccui::text(ui, blurbs[k], &blurb);
        }
    }

    section(ui, "Loaders", "Dots, bars, pulse, orbit and grid.");
    cui_box loaders{};
    loaders.gap = 36;
    loaders.align = CUI_ALIGN_CENTER;
    {
        auto row_scope = ccui::row(ui, loaders);
        for (int k = 0; k < 5; ++k) {
            ccui::LoaderOptions loader{};
            loader.style = static_cast<cui_loader_style>(k);
            loader.size = 28;
            ccui::loader(ui, &loader);
        }
    }

    section(ui, "Dock", "Icons grow as the pointer passes.");
    cui_box dock_row{};
    dock_row.width = CUI_FILL;
    dock_row.justify = CUI_JUSTIFY_CENTER;
    dock_row.height = CUI_PX(110);
    dock_row.align = CUI_ALIGN_END;
    {
        auto row_scope = ccui::row(ui, dock_row);
        {
            auto dock = ccui::dock(ui, "dock");

            ccui::DockItemOptions files{};
            files.color = CUI_RGB(0x3b82f6);
            files.running = true;
            if (ccui::dock_item(ui, CUI_ICON_FOLDER, "Files", &files)) ccui::toast(ui, "Files");

            ccui::DockItemOptions mail{};
            mail.color = CUI_RGB(0x0ea5e9);
            mail.badge = 3;
            mail.running = true;
            ccui::dock_item(ui, CUI_ICON_MAIL, "Mail", &mail);

            ccui::DockItemOptions calendar{};
            calendar.color = CUI_RGB(0xef4444);
            ccui::dock_item(ui, CUI_ICON_CALENDAR, "Calendar", &calendar);

            ccui::DockItemOptions music{};
            music.color = CUI_RGB(0xec4899);
            music.running = true;
            ccui::dock_item(ui, CUI_ICON_MUSIC, "Music", &music);

            ccui::DockItemOptions terminal{};
            terminal.color = CUI_RGB(0x27272a);
            ccui::dock_item(ui, CUI_ICON_SQUARE_TERMINAL, "Terminal", &terminal);

            ccui::DockItemOptions design{};
            design.color = CUI_RGB(0x8b5cf6);
            ccui::dock_item(ui, CUI_ICON_PALETTE, "Design", &design);

            ccui::dock_separator(ui);
            ccui::dock_item(ui, CUI_ICON_SETTINGS, "Settings");
            ccui::dock_item(ui, CUI_ICON_TRASH_2, "Trash");
        }
    }

    cui_box media_row{};
    media_row.gap = 28;
    media_row.align = CUI_ALIGN_START;
    media_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, media_row);

        cui_box tiles_column{};
        tiles_column.width = CUI_GROW(1);
        tiles_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, tiles_column);
            section(ui, "Control tiles", "Big toggles for quick settings.");

            cui_box tiles{};
            tiles.dir = CUI_GRID;
            tiles.columns = 2;
            tiles.gap = 10;
            tiles.width = CUI_PX(300);
            {
                auto tiles_scope = ccui::box(ui, tiles);

                ccui::TileOptions wifi_tile{};
                wifi_tile.icon = CUI_ICON_WIFI;
                wifi_tile.detail = wifi ? "Home" : "Off";
                ccui::control_tile(ui, "Wi-Fi", wifi, &wifi_tile);

                ccui::TileOptions hotspot_tile{};
                hotspot_tile.icon = CUI_ICON_RADIO;
                ccui::control_tile(ui, "Hotspot", hotspot, &hotspot_tile);

                ccui::TileOptions focus_tile{};
                focus_tile.icon = CUI_ICON_MOON;
                focus_tile.detail = focus ? "Until 6 pm" : "Off";
                ccui::control_tile(ui, "Focus", focus, &focus_tile);

                ccui::TileOptions airdrop_tile{};
                airdrop_tile.icon = CUI_ICON_SHARE_2;
                airdrop_tile.detail = airdrop ? "Everyone" : "Contacts only";
                ccui::control_tile(ui, "AirShare", airdrop, &airdrop_tile);
            }

            ccui::TileOptions dark{};
            dark.icon = CUI_ICON_SUN;
            dark.wide = true;
            dark.width = CUI_PX(300);
            ccui::control_tile(ui, "Dark appearance", dark_tile, &dark);
        }

        cui_box player_column{};
        player_column.width = CUI_GROW(1);
        player_column.gap = 10;
        {
            auto column_scope = ccui::column(ui, player_column);
            section(ui, "Now playing", "Artwork, a scrubber and transport.");
            const int event = ccui::now_playing(ui, "np", np);
            if (event & CUI_PLAYER_NEXT) ccui::toast(ui, "Next track");
            if (np.playing) {
                np.position += ccui::delta_time(ui);
                if (np.position > np.duration) np.position = 0;
            }

            section(ui, "Waveform", "Click or drag to seek.");
            cui_card_opts wave_card{};
            wave_card.pad = 14;
            wave_card.gap = 8;
            wave_card.width = CUI_PX(360);
            {
                auto card_scope = ccui::card(ui, wave_card);

                cui_box wave_row{};
                wave_row.gap = 12;
                wave_row.align = CUI_ALIGN_CENTER;
                wave_row.width = CUI_FILL;
                {
                    auto wave_scope = ccui::row(ui, wave_row);

                    ccui::ButtonOptions play{};
                    play.size = CUI_SIZE_SM;
                    play.variant = CUI_BUTTON_SECONDARY;
                    ccui::icon_button(ui, CUI_ICON_PLAY, &play);

                    cui_box wave_box{};
                    wave_box.width = CUI_FILL;
                    {
                        auto box_scope = ccui::box(ui, wave_box);
                        ccui::WaveformOptions wave{};
                        wave.height = 34;
                        ccui::waveform(ui, "wave", peaks, 96, progress, &wave);
                    }

                    ccui::TextOptions elapsed{};
                    elapsed.size = 12;
                    elapsed.tabular = true;
                    elapsed.color = CUI_COLOR_TEXT_MUTED;
                    ccui::text(ui, "0:42", &elapsed);
                }
            }

            section(ui, "Tab bar", "For compact layouts.");
            static const cui_tab_bar_item tabs[] = {
                {CUI_ICON_HOUSE, "Home", 0},
                {CUI_ICON_SEARCH, "Search", 0},
                {CUI_ICON_INBOX, "Inbox", 4},
                {CUI_ICON_USER, "Profile", 0},
            };
            ccui::TabBarOptions tab_opts{};
            tab_opts.width = CUI_PX(360);
            ccui::tab_bar(ui, "tabs", tabs, 4, tab, &tab_opts);
        }
    }
}

/* ---- AI ------------------------------------------------------------------ */

void page_ai(ccui::ContextRef ui) {
    static char draft[512] = {};
    static int model = 0;
    static int vote = 0;
    static int removed = -1;
    static bool busy = false;
    static double started = -1;
    static const char* files[] = {"quarterly-report.pdf", "metrics.csv"};
    static int file_count = 2;
    static const cui_model models[] = {
        {"Atlas", "Longer answers, reads files and code", "New", CUI_ICON_LAYERS},
        {"Atlas Fast", "Short answers in about a second", nullptr, CUI_ICON_ZAP},
        {"Atlas Mini", "Runs on your own machine", nullptr, CUI_ICON_BOX},
    };
    static const cui_source sources[] = {
        {"Immediate mode GUIs and why they keep coming back",
         "https://fieldnotes.dev/immediate-mode",
         "A look at retained and immediate mode toolkits and the trade offs between them."},
        {"Notes on subpixel text positioning", "https://glyphlab.io/notes/subpixel",
         "Shaping, hinting and subpixel positioning explained with examples."},
        {"Spring physics for interface motion", "https://motionbook.dev/springs",
         "Why spring physics feel more natural than cubic beziers for interface motion."},
    };

    const double now = ccui::time(ui);
    if (busy && started < 0) started = now;
    if (!busy) started = -1;
    const float elapsed = busy ? static_cast<float>(now - started) : 0.0f;
    if (busy && elapsed > 9) busy = false;

    cui_box ai_row{};
    ai_row.gap = 28;
    ai_row.align = CUI_ALIGN_START;
    ai_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, ai_row);

        cui_box conversation{};
        conversation.width = CUI_GROW(1.6f);
        conversation.gap = 14;
        {
            auto column_scope = ccui::column(ui, conversation);
            section(ui, "Conversation",
                    "Reasoning, tool calls, an answer with sources, and the composer.");

            ccui::ChatOptions question{};
            question.mine = true;
            ccui::chat_message(ui, "Why do immediate mode toolkits feel so fast? Cite a few sources.",
                               &question);

            ccui::ReasoningOptions thinking{};
            thinking.thinking = busy;
            thinking.seconds = busy ? elapsed : 8.0f;
            if (auto reasoning = ccui::reasoning(ui, "think", thinking)) {
                ccui::TextOptions thought{};
                thought.size = 13.5f;
                thought.color = CUI_COLOR_TEXT_SECONDARY;
                ccui::text(ui,
                           "The question is about perceived speed. Two parts: how little work a "
                           "frame does, and how quickly input shows up on screen.",
                           &thought);
                ccui::text(ui,
                           "Look for sources on retained versus immediate mode, text rendering "
                           "cost and motion.",
                           &thought);
            }

            ccui::ToolCallOptions search{};
            search.icon = CUI_ICON_GLOBE;
            search.detail = "immediate mode gui performance";
            search.status = CUI_TASK_DONE;
            search.seconds = 1.4f;
            search.input = "{\"query\": \"immediate mode gui performance\", \"limit\": 5}";
            search.output =
                "{\"results\": [{\"title\": \"Immediate mode GUIs\", \"url\": "
                "\"https://fieldnotes.dev/immediate-mode\"}], \"took_ms\": 1380}";
            ccui::tool_call(ui, "search", "web_search", &search);

            ccui::ToolCallOptions read{};
            read.icon = CUI_ICON_FILE_TEXT;
            read.detail = "quarterly-report.pdf";
            read.status = busy ? CUI_TASK_RUNNING : CUI_TASK_DONE;
            read.seconds = busy ? elapsed : 2.1f;
            ccui::tool_call(ui, "read", "read_file", &read);

            if (busy) {
                ccui::AgentStatusOptions status{};
                status.status = CUI_TASK_RUNNING;
                status.seconds = elapsed;
                ccui::agent_status(ui, "Reading quarterly-report.pdf", &status);
            }

            ccui::TextFxOptions answer{};
            answer.size = 15;
            ccui::typewriter(
                ui, "answer",
                "They do very little work per frame: the interface is rebuilt from your data, laid "
                "out once and drawn in a handful of batches, so there is no tree of objects to "
                "keep in sync. Text is the expensive part, which is why glyphs are cached in an "
                "atlas, and motion feels quick when it is driven by springs instead of fixed "
                "curves.",
                &answer);

            cui_box citations{};
            citations.gap = 6;
            citations.align = CUI_ALIGN_CENTER;
            {
                auto citation_scope = ccui::row(ui, citations);
                ccui::TextOptions label{};
                label.size = 12;
                label.color = CUI_COLOR_TEXT_MUTED;
                ccui::text(ui, "Sources", &label);
                for (int k = 0; k < 3; ++k) ccui::citation(ui, k + 1, sources[k]);
            }

            ccui::source_list(ui, "sources", sources, 3);

            cui_box actions{};
            actions.gap = 8;
            actions.align = CUI_ALIGN_CENTER;
            actions.width = CUI_FILL;
            {
                auto actions_scope = ccui::row(ui, actions);

                ccui::ResponseActionsOptions response{};
                response.copy_text = "They do very little work per frame.";
                response.vote = &vote;
                const int event = ccui::response_actions(ui, "actions", &response);
                if (event & CUI_RESPONSE_REGENERATE) busy = true;

                ccui::spacer(ui);

                static const cui_viz_item parts[] = {
                    {"System", 3200}, {"Files", 41800}, {"Messages", 68400}};
                ccui::ContextMeterOptions meter{};
                meter.parts = parts;
                meter.part_count = 3;
                ccui::context_meter(ui, "ctx", 113400.0f, 200000.0f, &meter);
            }

            ccui::ComposerOptions composer{};
            composer.placeholder = "Ask a follow up";
            composer.busy = busy;
            composer.attachments = files;
            composer.attachment_count = file_count;
            composer.removed = &removed;
            composer.models = models;
            composer.model_count = 3;
            composer.model = &model;
            const int event =
                ccui::chat_composer(ui, "composer", draft, sizeof draft, &composer);
            if (event & CUI_COMPOSER_SEND) {
                draft[0] = 0;
                busy = true;
            }
            if (event & CUI_COMPOSER_STOP) busy = false;
            if ((event & CUI_COMPOSER_REMOVE) && removed >= 0 && removed < file_count) {
                for (int k = removed; k < file_count - 1; ++k) files[k] = files[k + 1];
                --file_count;
            }
            if (event & CUI_COMPOSER_ATTACH) {
                ccui::ToastOptions toast{};
                toast.description = "Drop files on the window, too.";
                ccui::toast(ui, "Attach files", &toast);
            }
        }

        cui_box side{};
        side.width = CUI_GROW(1);
        side.gap = 14;
        {
            auto column_scope = ccui::column(ui, side);
            section(ui, "Agent plan", "Steps and their status.");
            ccui::AgentPlanOptions plan{};
            plan.title = "Research plan";
            cui_plan_step steps[] = {
                {"Search for sources", "3 results", CUI_TASK_DONE},
                {"Read the attached report", busy ? "Page 12 of 40" : "40 pages",
                 busy ? CUI_TASK_RUNNING : CUI_TASK_DONE},
                {"Compare the numbers with last quarter", nullptr,
                 busy ? CUI_TASK_PENDING : CUI_TASK_DONE},
                {"Draft the summary", nullptr, busy ? CUI_TASK_PENDING : CUI_TASK_RUNNING},
                {"Check the citations", nullptr, CUI_TASK_PENDING},
            };
            ccui::agent_plan(ui, "plan", steps, 5, &plan);

            section(ui, "Suggestions", "Ways to start.");
            static const cui_prompt_suggestion suggestions[] = {
                {CUI_ICON_CODE, "Explain this code", "Walk through what it does"},
                {CUI_ICON_CHART_BAR, "Analyze a dataset", "Find trends and outliers"},
                {CUI_ICON_PENCIL, "Draft an email", "Clear and friendly"},
                {CUI_ICON_BUG, "Debug an error", "Paste the stack trace"},
            };
            ccui::PromptSuggestionsOptions suggestion_opts{};
            suggestion_opts.columns = 1;
            const int choice =
                ccui::prompt_suggestions(ui, "sugg", suggestions, 4, &suggestion_opts);
            if (choice >= 0) {
                std::snprintf(draft, sizeof draft, "%s: ", suggestions[choice].title);
            }
        }
    }
}

/* ---- audio ---------------------------------------------------------------- */

void page_audio(ccui::ContextRef ui) {
    static float cutoff = 1800;
    static float resonance = 0.3f;
    static float attack = 12;
    static float pan = 0.15f;
    static float faders[6] = {-4, -9, 0, -15, -6, -2};
    static int tick = 0;
    ++tick;
    static const char* names[6] = {"Kick", "Snare", "Bass", "Keys", "Vocals", "FX"};
    static const float marks[] = {6, 0, -6, -12, -24, -48};

    float levels[6][2];
    for (int k = 0; k < 6; ++k) {
        for (int c = 0; c < 2; ++c) {
            const float t = static_cast<float>(tick + c * 5) / 60.0f;
            const float beat = std::fmod(t * (1.8f + 0.2f * k) + k * 0.31f, 1.0f);
            levels[k][c] = (0.3f + 0.1f * k) * (0.2f + 0.8f * std::exp(-beat * (2.5f + k)));
        }
    }

    static int tour = -1;
    static cui_tour_step steps[3] = {
        {0, "Turn a knob",
         "Drag up and down. Hold Shift for fine steps, double-click to reset.",
         CUI_PLACE_BOTTOM_START},
        {0, "Watch the levels",
         "Bars fall back after each peak; the mark above them holds the peak a moment.",
         CUI_PLACE_TOP_START},
        {0, "Ride the faders", "Click a fader, then use the wheel or the arrow keys.",
         CUI_PLACE_LEFT_START},
    };

    ccui::ButtonOptions take_tour{};
    take_tour.icon = CUI_ICON_SPARKLES;
    take_tour.variant = CUI_BUTTON_OUTLINE;
    if (ccui::button(ui, "Take the tour", &take_tour)) tour = 0;

    cui_box audio_row{};
    audio_row.gap = 16;
    audio_row.wrap = true;
    audio_row.align = CUI_ALIGN_START;
    {
        auto row_scope = ccui::row(ui, audio_row);

        cui_card_opts synth_card{};
        synth_card.gap = 16;
        synth_card.min_width = 280;
        {
            auto card_scope = ccui::card(ui, synth_card);
            ccui::heading(ui, "Synth", 4);

            cui_box knobs{};
            knobs.gap = 14;
            knobs.wrap = true;
            {
                auto knobs_scope = ccui::row(ui, knobs);

                ccui::KnobOptions cutoff_opts{};
                cutoff_opts.unit = "Hz";
                cutoff_opts.log_scale = true;
                cutoff_opts.reset = 1000;
                ccui::knob(ui, "Cutoff", cutoff, 20.0f, 20000.0f, &cutoff_opts);
                steps[0].target = ccui::last_id(ui);

                ccui::KnobOptions resonance_opts{};
                resonance_opts.format = "%.2f";
                ccui::knob(ui, "Resonance", resonance, 0.0f, 1.0f, &resonance_opts);

                ccui::KnobOptions attack_opts{};
                attack_opts.unit = "ms";
                attack_opts.log_scale = true;
                attack_opts.reset = 10;
                ccui::knob(ui, "Attack", attack, 1.0f, 2000.0f, &attack_opts);

                ccui::KnobOptions pan_opts{};
                pan_opts.bipolar = true;
                pan_opts.format = "%+.2f";
                ccui::knob(ui, "Pan", pan, -1.0f, 1.0f, &pan_opts);
            }

            float master[2] = {levels[0][0] * 1.4f, levels[4][1] * 1.3f};
            ccui::LevelMeterOptions meter{};
            meter.horizontal = true;
            meter.length = 240;
            meter.scale = true;
            meter.segmented = true;
            ccui::level_meter(ui, "master", master, 2, &meter);
            steps[1].target = ccui::last_id(ui);
        }

        cui_card_opts faders_card{};
        faders_card.dir = CUI_ROW;
        faders_card.gap = 8;
        faders_card.wrap = true;
        {
            auto card_scope = ccui::card(ui, faders_card);
            for (int k = 0; k < 6; ++k) {
                auto id = ccui::id_scope(ui, k);
                ccui::FaderOptions fader{};
                fader.unit = "dB";
                fader.length = 180;
                fader.ticks = k == 0 ? marks : nullptr;
                fader.tick_count = k == 0 ? 6 : 0;
                fader.meter = levels[k];
                fader.meter_channels = 2;
                ccui::fader(ui, names[k], faders[k], -48.0f, 6.0f, &fader);
                if (k == 2) steps[2].target = ccui::last_id(ui);
            }
        }
    }

    if (tour >= 0) ccui::tour(ui, "audio-tour", steps, 3, tour);
}

/* ---- files ---------------------------------------------------------------- */

/* the local disk, or a few made-up files where there is none (the browser build) */
int files_list(void* user, const char* path, cui_file_entry* out, int cap, char* names,
               std::size_t names_cap, bool hidden) {
    const int n = ccui::fs_list(user, path, out, cap, names, names_cap, hidden);
    if (n >= 0 || std::strcmp(path, ".")) return n;
    static const char* demo[] = {"assets", "src", "README.md", "notes.txt", "cover.png",
                                  "report.pdf"};
    for (int k = 0; k < 6 && k < cap; ++k) {
        out[k] = cui_file_entry{demo[k], k < 2, static_cast<std::uint64_t>(k * 13100),
                                1730000000 + k * 86400};
    }
    return 6;
}

/* A made-up project whose files you drag between folders. */
constexpr int kGtCount = 14;
struct GtFile {
    const char* name;
    int parent;
    const char* size;
    const char* kind;
};
const GtFile kGtFiles[kGtCount] = {
    {"src", -1, "", "Folder"},             {"core.c", 0, "24 KB", "C source"},
    {"layout.c", 0, "31 KB", "C source"},  {"widgets.c", 0, "54 KB", "C source"},
    {"render", 0, "", "Folder"},           {"software.c", 4, "34 KB", "C source"},
    {"opengl.c", 4, "21 KB", "C source"},  {"docs", -1, "", "Folder"},
    {"guide.md", 7, "18 KB", "Markdown"},  {"components.md", 7, "77 KB", "Markdown"},
    {"assets", -1, "", "Folder"},          {"logo.png", 10, "12 KB", "PNG image"},
    {"README.md", -1, "6 KB", "Markdown"}, {"LICENSE", -1, "1 KB", "Text"},
};

cui_tree_node gt_nodes[kGtCount];
int gt_root = 0;
int gt_cursor = -1;
char gt_status[160] = "Drag files and folders to move them. Hold over a closed folder to open it.";

const char* gt_label(void* user, int n) {
    (void)user;
    return kGtFiles[n].name;
}

bool gt_folder(int n) { return (gt_nodes[n].flags & CUI_TREE_HAS_CHILDREN) != 0; }

void gt_init() {
    int last[kGtCount + 1]; /* the last child linked so far, per parent (the top level at kGtCount) */
    for (int k = 0; k <= kGtCount; ++k) last[k] = -1;
    gt_root = 0;
    for (int k = 0; k < kGtCount; ++k) {
        const int parent = kGtFiles[k].parent;
        gt_nodes[k] = cui_tree_node{};
        gt_nodes[k].parent = parent;
        gt_nodes[k].first_child = -1;
        gt_nodes[k].next_sibling = -1;
        gt_nodes[k].flags =
            std::strcmp(kGtFiles[k].kind, "Folder") ? 0u : CUI_TREE_HAS_CHILDREN;
        int* link = &last[parent >= 0 ? parent : kGtCount];
        if (*link >= 0) gt_nodes[*link].next_sibling = k;
        else if (parent >= 0) gt_nodes[parent].first_child = k;
        *link = k;
    }
    gt_nodes[0].flags |= CUI_TREE_OPEN;
    gt_nodes[7].flags |= CUI_TREE_OPEN;
}

/* The menu of node n: what a file manager offers on a right click. */
void gt_menu(ccui::ContextRef ui, int n) {
    const char* name = kGtFiles[n].name;
    if (gt_folder(n)) {
        const bool open = (gt_nodes[n].flags & CUI_TREE_OPEN) != 0;
        ccui::MenuItemOptions item{};
        item.icon = open ? CUI_ICON_FOLDER : CUI_ICON_FOLDER_OPEN;
        if (ccui::menu_item(ui, open ? "Collapse" : "Expand", &item))
            gt_nodes[n].flags ^= CUI_TREE_OPEN;
    } else {
        ccui::MenuItemOptions item{};
        item.icon = CUI_ICON_EXTERNAL_LINK;
        if (ccui::menu_item(ui, "Open", &item))
            std::snprintf(gt_status, sizeof gt_status, "Opened %s.", name);
    }
    {
        ccui::MenuItemOptions item{};
        item.icon = CUI_ICON_COPY;
        if (ccui::menu_item(ui, "Copy name", &item)) {
            ccui::set_clipboard_text(ui, name);
            std::snprintf(gt_status, sizeof gt_status, "Copied \xe2\x80\x9c%s\xe2\x80\x9d.", name);
        }
    }
    {
        ccui::MenuItemOptions item{};
        item.icon = CUI_ICON_INFO;
        if (ccui::menu_item(ui, "Info", &item)) {
            int kids = 0;
            for (int k = gt_nodes[n].first_child; k >= 0; k = gt_nodes[k].next_sibling) kids++;
            if (gt_folder(n))
                std::snprintf(gt_status, sizeof gt_status, "%s: folder, %d item%s.", name, kids,
                              kids == 1 ? "" : "s");
            else
                std::snprintf(gt_status, sizeof gt_status, "%s: %s, %s.", name, kGtFiles[n].kind,
                              kGtFiles[n].size);
        }
    }
    ccui::menu_separator(ui);
    {
        ccui::MenuItemOptions item{};
        item.icon = CUI_ICON_ARROW_UP;
        item.disabled = gt_nodes[n].parent < 0;
        if (ccui::menu_item(ui, "Move to top level", &item)) {
            int last = gt_root;
            while (gt_nodes[last].next_sibling >= 0) last = gt_nodes[last].next_sibling;
            gt_root = ccui::tree_move(gt_nodes, kGtCount, gt_root, &n, 1, last, CUI_TREE_DROP_AFTER);
            std::snprintf(gt_status, sizeof gt_status, "Moved %s to the top level.", name);
        }
    }
}

void gt_tree(ccui::ContextRef ui) {
    static bool init = false;
    if (!init) {
        gt_init();
        init = true;
    }
    static const cui_grid_column cols[] = {
        {"Name", 240, CUI_TEXT_LEFT, false, false, 0},
        {"Size", 90, CUI_TEXT_RIGHT, false, false, 1},
        {"Kind", 120, CUI_TEXT_LEFT, false, false, 2},
    };

    ccui::TreeTableOptions opts{};
    opts.height = CUI_PX(400);
    opts.root = gt_root;
    opts.cursor = &gt_cursor;
    opts.guides = true;
    opts.label = gt_label;
    opts.draggable = true;

    auto table = ccui::tree_table(ui, "project", cols, 3, gt_nodes, kGtCount, &opts);
    for (int n; (n = ccui::tree_table_row(ui)) >= 0;) {
        const char* icon = !gt_folder(n)               ? CUI_ICON_FILE
                           : (gt_nodes[n].flags & CUI_TREE_OPEN) ? CUI_ICON_FOLDER_OPEN
                                                                : CUI_ICON_FOLDER;
        ccui::tree_table_name(ui, kGtFiles[n].name, icon);
        ccui::data_grid_cell_text(ui, kGtFiles[n].size);
        ccui::data_grid_cell_text(ui, kGtFiles[n].kind);
    }
    const ccui::TreeTableEvents events = table.end();
    /* every child is linked already: a folder that asks for more (one emptied by a move) has none */
    for (int k = 0; k < events.load_count; ++k)
        gt_nodes[events.load[k]].flags &= ~static_cast<std::uint32_t>(CUI_TREE_LOADING);
    if (events.drop_count > 0) {
        const int target = events.drop_target;
        gt_root = ccui::tree_move(gt_nodes, kGtCount, gt_root, events.dropped, events.drop_count,
                                  target, events.drop_where);
        const int parent =
            events.drop_where == CUI_TREE_DROP_INSIDE ? target : gt_nodes[target].parent;
        if (parent >= 0) gt_nodes[parent].flags |= CUI_TREE_OPEN; /* keep the moved nodes in view */
        const char* what = events.drop_count == 1 ? kGtFiles[events.dropped[0]].name : nullptr;
        char many[32];
        std::snprintf(many, sizeof many, "%d items", events.drop_count);
        if (parent >= 0)
            std::snprintf(gt_status, sizeof gt_status, "Moved %s into %s.", what ? what : many,
                          kGtFiles[parent].name);
        else
            std::snprintf(gt_status, sizeof gt_status, "Moved %s to the top level.",
                          what ? what : many);
    }

    int menu_node = -1;
    if (auto menu = ccui::tree_table_menu(ui, "project", menu_node)) gt_menu(ui, menu_node);

    cui_box reset_row{};
    reset_row.gap = 8;
    reset_row.align = CUI_ALIGN_CENTER;
    reset_row.wrap = true;
    {
        auto row_scope = ccui::row(ui, reset_row);

        ccui::ButtonOptions reset{};
        reset.icon = CUI_ICON_ROTATE_CCW;
        reset.variant = CUI_BUTTON_OUTLINE;
        if (ccui::button(ui, "Reset", &reset)) {
            gt_init();
            gt_cursor = -1;
            std::snprintf(gt_status, sizeof gt_status, "Back to the start.");
        }
        ccui::muted(ui, gt_status);
    }
}

void page_files(ccui::ContextRef ui) {
    static char folder[1024] = ".";    static bool open_dialog = false;
    static bool save_dialog = false;
    static char chosen[1024] = {};

    section(ui, "File browser", "Double-click to open; type to jump; Backspace goes up.");
    ccui::FileBrowserOptions browser{};
    browser.list = files_list;
    browser.height = CUI_PX(380);
    const ccui::FileBrowserResult result =
        ccui::file_browser(ui, "files", folder, sizeof folder, &browser);
    if (result.picked) std::snprintf(chosen, sizeof chosen, "%s", result.picked);

    cui_box buttons{};
    buttons.gap = 8;
    buttons.align = CUI_ALIGN_CENTER;
    buttons.wrap = true;
    {
        auto row_scope = ccui::row(ui, buttons);

        ccui::ButtonOptions open{};
        open.icon = CUI_ICON_FOLDER_OPEN;
        if (ccui::button(ui, "Open…", &open)) open_dialog = true;

        ccui::ButtonOptions save{};
        save.icon = CUI_ICON_DOWNLOAD;
        if (ccui::button(ui, "Save as…", &save)) save_dialog = true;

        if (chosen[0]) ccui::muted(ui, chosen);
    }

    ccui::FilePickerOptions open_opts{};
    open_opts.list = files_list;
    ccui::file_picker(ui, "open", open_dialog, chosen, sizeof chosen, &open_opts);

    ccui::FilePickerOptions save_opts{};
    save_opts.list = files_list;
    save_opts.save = true;
    save_opts.name = "untitled.txt";
    ccui::file_picker(ui, "save", save_dialog, chosen, sizeof chosen, &save_opts);

    section(ui, "Tree table",
            "Drag rows to move them: before, after or into a folder. Esc cancels; Shift and Ctrl "
            "select several. Right-click a row, or press Shift+F10, for its menu.");
    gt_tree(ui);

    /* a small shell over the same folder */
    static cui_terminal_buffer term{};
    static char term_text[64 * 1024];
    static cui_terminal_line term_lines[1024];
    if (!term.line_cap) {
        ccui::terminal_init(term, term_text, sizeof term_text, term_lines, 1024);
        ccui::terminal_write(term, "Type \x1b[1mhelp\x1b[0m for the commands.\n");
    }

    section(ui, "Terminal",
            "Colors, \\r progress, history on Up and Down, Ctrl+C, Ctrl+L, drag to select.");
    ccui::TerminalOptions terminal_opts{};
    terminal_opts.height = 300;
    terminal_opts.prompt = "> ";
    const ccui::TerminalResult tr = ccui::terminal(ui, "shell", term, &terminal_opts);
    if (tr.command) {
        const char* command = tr.command;
        if (!std::strcmp(command, "help")) {
            ccui::terminal_write(
                term,
                "  \x1b[36mls\x1b[0m      the folder above\n  \x1b[36mcolors\x1b[0m  the 16 "
                "colors\n  \x1b[36mbuild\x1b[0m   a progress bar\n  \x1b[36mecho\x1b[0m    "
                "prints its words\n  \x1b[36mclear\x1b[0m   empties the screen\n");
        } else if (!std::strcmp(command, "ls")) {
            static cui_file_entry entries[256];
            static char names[16384];
            const int n = files_list(nullptr, folder, entries, 256, names, sizeof names, false);
            for (int k = 0; k < n; ++k) {
                ccui::terminal_printf(term, entries[k].dir ? "\x1b[1;34m%s/\x1b[0m\n" : "%s\n",
                                      entries[k].name);
            }
            if (n < 0) ccui::terminal_write(term, "\x1b[31mls: cannot read this folder\x1b[0m\n");
        } else if (!std::strcmp(command, "colors")) {
            for (int k = 0; k < 16; ++k) {
                ccui::terminal_printf(term, "\x1b[%dm\xe2\x96\x88\xe2\x96\x88\x1b[0m%s",
                                      k < 8 ? 30 + k : 82 + k,
                                      k == 7 || k == 15 ? "\n" : " ");
            }
        } else if (!std::strcmp(command, "build")) {
            for (int k = 0; k <= 20; ++k) {
                char bar[96];
                int m = 0;
                for (int j = 0; j < 20; ++j) {
                    m += std::snprintf(bar + m, sizeof bar - m, "%s",
                                       j < k ? "\xe2\x96\x88" : "\xe2\x96\x91");
                }
                ccui::terminal_printf(term, "\r\x1b[32m%s\x1b[0m %3d%%", bar, k * 5);
            }
            ccui::terminal_write(term, "\n\x1b[32mdone\x1b[0m\n");
        } else if (!std::strncmp(command, "echo", 4) &&
                   (command[4] == ' ' || !command[4])) {
            ccui::terminal_printf(term, "%s\n", command[4] ? command + 5 : "");
        } else if (!std::strcmp(command, "clear")) {
            ccui::terminal_clear(term);
        } else if (command[0]) {
            ccui::terminal_printf(term, "\x1b[31m%s: command not found\x1b[0m\n", command);
        }
    }
    if (tr.interrupt) ccui::toast(ui, "Interrupted");
}

/* ---- developer tools ----------------------------------------------------- */

static cui_kv_pair kv_pairs[12];
static int kv_n = -1;

void devtools_kv(ccui::ContextRef ui) {
    if (kv_n < 0) {
        kv_n = 4;
        std::snprintf(kv_pairs[0].key, sizeof kv_pairs[0].key, "Authorization");
        std::snprintf(kv_pairs[0].value, sizeof kv_pairs[0].value, "Bearer 4f9c2e81d0b7a6");
        kv_pairs[0].enabled = true;
        kv_pairs[0].secret = true;
        std::snprintf(kv_pairs[1].key, sizeof kv_pairs[1].key, "Accept");
        std::snprintf(kv_pairs[1].value, sizeof kv_pairs[1].value, "application/json");
        kv_pairs[1].enabled = true;
        std::snprintf(kv_pairs[2].key, sizeof kv_pairs[2].key, "X-Request-Id");
        std::snprintf(kv_pairs[2].value, sizeof kv_pairs[2].value, "7d1c0a");
        kv_pairs[2].enabled = false;
        std::snprintf(kv_pairs[3].key, sizeof kv_pairs[3].key, "Accept");
        std::snprintf(kv_pairs[3].value, sizeof kv_pairs[3].value, "text/html");
        kv_pairs[3].enabled = true;
    }
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 680;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::TextOptions label{};
        label.font = CUI_FONT_MEDIUM;
        ccui::text(ui, "Headers", &label);
        ccui::kv_editor(ui, "headers", kv_pairs, kv_n, 12);
    }
}

static const cui_diagnostic pbm_diags[] = {
    {CUI_SEVERITY_ERROR, "use of undeclared identifier 'frame_time'", "src/render/timing.c", 42,
     17, "clang", "undeclared-var"},
    {CUI_SEVERITY_WARNING, "unused variable 'scale'", "src/render/timing.c", 88, 11, "clang",
     "-Wunused-variable"},
    {CUI_SEVERITY_ERROR, "incompatible pointer types passing 'float *' to 'double *'",
     "src/core/layout.c", 210, 33, "clang", "-Wincompatible-pointer-types"},
    {CUI_SEVERITY_WARNING, "implicit conversion loses floating-point precision",
     "src/core/layout.c", 318, 22, "clang", "-Wfloat-conversion"},
    {CUI_SEVERITY_INFO, "function 'measure' could be declared static", "src/core/layout.c", 402, 6,
     "clang-tidy", "misc-use-internal-linkage"},
    {CUI_SEVERITY_HINT, "loop variable copied on each iteration; consider a pointer",
     "src/app/main.c", 51, 9, "clang-tidy", "performance-for-range-copy"},
    {CUI_SEVERITY_WARNING, "comparison of integers of different signs", "src/app/main.c", 77, 18,
     "gcc", "-Wsign-compare"},
};

void devtools_problems(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 760;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::ProblemsOptions options{};
        options.height = 300;
        ccui::problems(ui, "problems", pbm_diags,
                       static_cast<int>(sizeof pbm_diags / sizeof pbm_diags[0]), &options);
    }
}

static int pl_sel = 3;

void devtools_pipeline(ccui::ContextRef ui) {
    static const char* stages[] = {"Build", "Test", "Package", "Deploy"};
    static const cui_pipeline_job jobs[] = {
        {"linux-x64", 0, CUI_JOB_PASSED, 142.0f, false},
        {"macos-arm64", 0, CUI_JOB_PASSED, 201.0f, false},
        {"windows-x64", 0, CUI_JOB_PASSED, 236.0f, false},
        {"unit", 1, CUI_JOB_PASSED, 64.0f, false},
        {"integration", 1, CUI_JOB_RUNNING, 95.0f, false},
        {"lint", 1, CUI_JOB_FAILED, 12.0f, true},
        {"docker image", 2, CUI_JOB_PENDING, -1.0f, false},
        {"release notes", 2, CUI_JOB_SKIPPED, -1.0f, false},
        {"staging", 3, CUI_JOB_PENDING, -1.0f, false},
        {"production", 3, CUI_JOB_PENDING, -1.0f, false},
    };
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 920;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::PipelineOptions options{};
        options.selected = &pl_sel;
        ccui::pipeline(ui, "run", stages, 4, jobs,
                       static_cast<int>(sizeof jobs / sizeof jobs[0]), &options);
    }
}

static const char* const qb_status[] = {"Open", "In progress", "Closed"};
static cui_query_field qb_fields[] = {
    {"Status", CUI_QUERY_CHOICE, qb_status, 3},
    {"Assignee", CUI_QUERY_TEXT, nullptr, 0},
    {"Priority", CUI_QUERY_NUMBER, nullptr, 0},
    {"Has PR", CUI_QUERY_BOOL, nullptr, 0},
};
static cui_query_node qb_nodes[16] = {
    {0, true, false, 0, 0, {}},
    {1, false, false, 0, 0, "Open"},
    {1, true, true, 0, 0, {}},
    {2, false, false, 1, 0, "me"},
    {2, false, false, 2, 2, "2"},
};
static int qb_n = 5;

void devtools_query(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 720;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::QueryOptions options{};
        options.width = CUI_FILL;
        ccui::query_builder(ui, "filter", qb_fields, 4, qb_nodes, qb_n, 16, &options);

        char text[256];
        ccui::query_text(qb_fields, 4, qb_nodes, qb_n, text, sizeof text);
        ccui::TextOptions summary{};
        summary.size = 12;
        summary.color = CUI_COLOR_TEXT_MUTED;
        ccui::text(ui, text, &summary);
    }
}

static char sc_cron[64] = "30 9 * * 1-5";

void devtools_schedule(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 560;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::ScheduleOptions options{};
        options.now = 1794211200;
        options.utc = true;
        options.next_count = 3;
        ccui::schedule_picker(ui, "backup", sc_cron, sizeof sc_cron, &options);
    }
}

static int km_mods = CUI_MOD_PRIMARY;

void devtools_keymap(ccui::ContextRef ui) {
    static const cui_keymap_binding bindings[] = {
        {{CUI_MOD_PRIMARY, CUI_KEY_S}, "Save", 0},
        {{CUI_MOD_PRIMARY, CUI_KEY_O}, "Open", 0},
        {{CUI_MOD_PRIMARY, CUI_KEY_N}, "New file", 0},
        {{CUI_MOD_PRIMARY, CUI_KEY_W}, "Close tab", 0},
        {{CUI_MOD_PRIMARY, CUI_KEY_P}, "Go to file", 1},
        {{CUI_MOD_PRIMARY, CUI_KEY_G}, "Go to line", 1},
        {{CUI_MOD_PRIMARY, CUI_KEY_F}, "Find", 2},
        {{CUI_MOD_PRIMARY, CUI_KEY_H}, "Replace", 2},
        {{CUI_MOD_PRIMARY, CUI_KEY_Z}, "Undo", 2},
        {{CUI_MOD_PRIMARY, CUI_KEY_Y}, "Redo", 2},
        {{CUI_MOD_PRIMARY, CUI_KEY_B}, "Build", 3},
        {{CUI_MOD_PRIMARY, CUI_KEY_R}, "Run", 3},
        {{CUI_MOD_PRIMARY, CUI_KEY_D}, "Debug", 3},
        {{CUI_MOD_PRIMARY, CUI_KEY_SLASH}, "Comment", 2},
        {{CUI_MOD_PRIMARY, CUI_KEY_E}, "Recent files", 1},
        {{CUI_MOD_PRIMARY, CUI_KEY_R}, "Rename symbol", 2},
        {{0, CUI_KEY_F5}, "Continue", 3},
        {{0, CUI_KEY_F9}, "Breakpoint", 3},
        {{0, CUI_KEY_F10}, "Step over", 3},
        {{0, CUI_KEY_F11}, "Step into", 3},
        {{0, CUI_KEY_F2}, "Rename", 2},
        {{0, CUI_KEY_F12}, "Definition", 1},
        {{CUI_MOD_PRIMARY | CUI_MOD_SHIFT, CUI_KEY_P}, "Commands", 1},
        {{CUI_MOD_PRIMARY | CUI_MOD_SHIFT, CUI_KEY_F}, "Find in files", 2},
    };
    static const char* categories[] = {"File", "Navigate", "Edit", "Run and debug"};
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 900;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::KeymapOptions options{};
        options.categories = categories;
        options.category_count = 4;
        options.mods = &km_mods;
        ccui::keymap(ui, "keys", bindings,
                     static_cast<int>(sizeof bindings / sizeof bindings[0]), &options);
    }
}

static const cui_commit cg_commits[] = {
    {"a91f3c2e", "Merge branch 'feature/trace-viewer'", "Maya Okafor", "2 hours ago",
     "main, origin/main", {1, 4}},
    {"7be04d19", "Docs: the trace viewer and the waterfall", "Maya Okafor", "3 hours ago", nullptr,
     {2, -1}},
    {"c3d8a7f0", "Fix the ruler's last tick on narrow panels", "Jonas Berg", "5 hours ago",
     nullptr, {3, -1}},
    {"1f22b9e4", "Release 1.2", "Jonas Berg", "yesterday", "tag: v1.2.0", {6, -1}},
    {"e8a0c55b", "Trace viewer: measure a range with Shift+drag", "Priya Nair", "yesterday",
     "feature/trace-viewer", {5, -1}},
    {"4d9e1a77", "Trace viewer: lanes, spans and markers", "Priya Nair", "2 days ago", nullptr,
     {6, -1}},
    {"90b7f3c1", "Merge pull request #21 from fix/atlas", "Maya Okafor", "3 days ago", nullptr,
     {7, 8}},
    {"52ce8d0a", "Faster soft shadows in software", "Lena Fischer", "3 days ago", nullptr,
     {9, -1}},
    {"b6f1e2d3", "Glyph atlas: compact after a zoom", "Aiko Tanaka", "4 days ago", "fix/atlas",
     {9, -1}},
    {"0aa4c9e8", "Right to left layout", "Omid Saadat", "5 days ago", nullptr, {-1, -1}},
};
static int cg_sel = 1;

void devtools_commits(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 920;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::CommitGraphOptions options{};
        options.selected = &cg_sel;
        options.height = 320;
        ccui::commit_graph(ui, "history", cg_commits,
                           static_cast<int>(sizeof cg_commits / sizeof cg_commits[0]), &options);
    }
}

static const cui_graph_node gv_nodes[] = {
    {"app", "executable", CUI_TONE_VIOLET},       {"ui", "libcui.a", CUI_TONE_INFO},
    {"net", "http client", CUI_TONE_INFO},        {"storage", "sqlite", CUI_TONE_TEAL},
    {"render", "software, OpenGL", CUI_TONE_INFO}, {"text", "fonts, shaping", CUI_TONE_INFO},
    {"tls", "mbedtls", CUI_TONE_WARNING},         {"zlib", nullptr, CUI_TONE_NEUTRAL},
    {"platform", "X11, Win32, Cocoa", CUI_TONE_INFO},
};
static const cui_graph_edge gv_edges[] = {
    {0, 1}, {0, 2}, {0, 3}, {1, 4}, {1, 5}, {1, 8}, {2, 6}, {2, 7}, {3, 7}, {5, 7}, {4, 8},
};
static int gv_sel = 1;

void devtools_graph(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 1000;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::GraphOptions options{};
        options.selected = &gv_sel;
        options.height = 340;
        ccui::graph_view(ui, "deps", gv_nodes, 9, gv_edges, 11, &options);
    }
}

static const cui_net_request wf_requests[] = {
    {"https://shop.example.com/", "GET", 200, "document", 18400, 0.000,
     {0.002f, 0.018f, 0.024f, 0.031f, 0.142f, 0.012f}},
    {"https://shop.example.com/assets/app.css", "GET", 200, "stylesheet", 42100, 0.232,
     {0.004f, 0, 0, 0, 0.061f, 0.022f}},
    {"https://shop.example.com/assets/app.js", "GET", 200, "script", 186000, 0.233,
     {0.005f, 0, 0, 0, 0.068f, 0.094f}},
    {"https://cdn.example.net/fonts/inter.woff2", "GET", 200, "font", 48200, 0.241,
     {0.003f, 0.021f, 0.019f, 0.028f, 0.044f, 0.018f}},
    {"https://shop.example.com/api/session", "POST", 401, "fetch", 312, 0.402,
     {0.002f, 0, 0, 0, 0.083f, 0.001f}},
    {"https://shop.example.com/api/products?page=1", "GET", 200, "fetch", 9600, 0.404,
     {0.002f, 0, 0, 0, 0.121f, 0.006f}},
    {"https://shop.example.com/img/hero.avif", "GET", 200, "image", 212000, 0.410,
     {0.012f, 0, 0, 0, 0.052f, 0.188f}},
    {"https://shop.example.com/img/p/1042.webp", "GET", 304, "image", 0, 0.538,
     {0.006f, 0, 0, 0, 0.038f, 0}},
    {"https://shop.example.com/img/p/1043.webp", "GET", 200, "image", 31200, 0.540,
     {0.008f, 0, 0, 0, 0.041f, 0.024f}},
    {"https://analytics.example.org/collect", "POST", 0, "ping", 0, 0.702,
     {0.004f, 0.026f, 0.031f, 0.036f, 0.12f, 0}},
};
static int wf_sel = 2;

void devtools_waterfall(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 1000;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::WaterfallOptions options{};
        options.selected = &wf_sel;
        options.height = 340;
        options.dom_loaded = 0.395;
        options.loaded = 0.68;
        ccui::waterfall(ui, "net", wf_requests,
                        static_cast<int>(sizeof wf_requests / sizeof wf_requests[0]), &options);
    }
}

static cui_trace_track tr_tracks[] = {
    {"Main thread"}, {"Render"}, {"Worker 1"}, {"Worker 2"}, {"GPU"}};
static cui_trace_span tr_spans[400];
static int tr_n = 0;
static cui_trace_view tr_view = {0.0042, 0.0418, 0, 0.0161, 0.0236};
static int tr_sel = -1;

void tr_add(const char* name, double start, double end, int track, int depth) {
    if (tr_n < 400) tr_spans[tr_n++] = cui_trace_span{name, start, end, track, depth, 0};
}

void tr_build() {
    for (int f = 0; f < 3; ++f) {
        const double t = f * 0.0166;
        tr_add("Frame", t + 0.0004, t + 0.0151, 0, 0);
        tr_add("Input", t + 0.0006, t + 0.0019, 0, 1);
        tr_add("Update", t + 0.0021, t + 0.0092, 0, 1);
        tr_add("Physics", t + 0.0023, t + 0.0051, 0, 2);
        tr_add("Animation", t + 0.0053, t + 0.0068, 0, 2);
        tr_add("Scripts", t + 0.0070, t + 0.0090, 0, 2);
        tr_add("Layout", t + 0.0094, t + 0.0121, 0, 1);
        tr_add("Measure", t + 0.0095, t + 0.0108, 0, 2);
        tr_add("Paint", t + 0.0123, t + 0.0149, 0, 1);
        tr_add("Record", t + 0.0124, t + 0.0139, 0, 2);
        tr_add("Submit", t + 0.0152, t + 0.0163, 1, 0);
        tr_add("Upload", t + 0.0153, t + 0.0157, 1, 1);
        tr_add("Encode", t + 0.0157, t + 0.0162, 1, 1);
        tr_add("Decode image", t + 0.0012, t + 0.0074, 2, 0);
        tr_add("Inflate", t + 0.0013, t + 0.0049, 2, 1);
        tr_add("Parse JSON", t + 0.0081, t + 0.0118, 3, 0);
        tr_add("Draw", t + 0.0164, t + 0.0166 + 0.0105, 4, 0);
    }
    ccui::trace_sort(tr_spans, tr_n);
}

static const cui_trace_marker tr_marks[] = {
    {"vsync", 0.0, CUI_TONE_NEUTRAL},
    {"vsync", 0.0166, CUI_TONE_NEUTRAL},
    {"GC pause", 0.0273, CUI_TONE_WARNING},
    {"vsync", 0.0332, CUI_TONE_NEUTRAL},
};

void devtools_trace(ccui::ContextRef ui) {
    if (!tr_n) tr_build();
    if (tr_sel < 0) {
        for (int i = 0; i < tr_n; ++i) {
            if (!std::strcmp(tr_spans[i].name, "Update") && tr_spans[i].start > 0.016 &&
                tr_spans[i].start < 0.03) {
                tr_sel = i;
            }
        }
    }
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 1000;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::TraceOptions options{};
        options.markers = tr_marks;
        options.marker_count = 4;
        options.height = 320;
        ccui::trace_view(ui, "trace", tr_tracks, 5, tr_spans, tr_n, tr_view, tr_sel, &options);
    }
}

void page_devtools(ccui::ContextRef ui) {
    section(ui, "Trace viewer",
            "Wheel scrolls lanes; wheel on the ruler zooms. Drag pans, Shift+drag measures.");
    devtools_trace(ui);
    section(ui, "Network waterfall",
            "Hover a bar for its timing; Up and Down move the selection.");
    devtools_waterfall(ui);
    section(ui, "Dependency graph",
            "Hover a node to light up its neighbours; wheel zooms, F fits.");
    devtools_graph(ui);
    section(ui, "Commit graph",
            "Branch lanes, merges and refs; only the rows in view are built.");
    devtools_commits(ui);
    section(ui, "Pipeline", "Stages of jobs; a stage sums up its jobs.");
    devtools_pipeline(ui);
    section(ui, "Problems", "Grouped by file; filter by severity or text, Enter opens.");
    devtools_problems(ui);
    section(ui, "Key-value editor",
            "Type in the empty row to add a pair; the lock hides a value.");
    devtools_kv(ui);
    section(ui, "Query builder", "Nested all and any groups.");
    devtools_query(ui);
    section(ui, "Schedule picker", "Writes a cron expression and shows the next runs.");
    devtools_schedule(ui);
    section(ui, "Keymap", "Shortcuts on a keyboard; keys bound twice are marked.");
    devtools_keymap(ui);
}

/* ---- more developer tools ------------------------------------------------ */

static char rx_pattern[128] = "(?<user>[\\w.]+)@(?<host>[\\w-]+)\\.(com|org)";
static char rx_text[1024] =
    "Contact maya.okafor@example.com or jonas@cui-lib.org for access.\n"
    "Old address: priya@legacy.net (no longer read).\n"
    "Support: help@example.com";

void devtools2_regex(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 760;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::RegexTesterOptions options{};
        options.height = 110;
        ccui::regex_tester(ui, "rx", rx_pattern, sizeof rx_pattern, rx_text, sizeof rx_text,
                           &options);
    }
}

static const cui_test_item tx_items[] = {
    {"layout", 0, CUI_JOB_PENDING, 0.0f, nullptr},
    {"row distributes extra space", 1, CUI_JOB_PASSED, 0.004f, nullptr},
    {"wraps to the next line", 1, CUI_JOB_PASSED, 0.006f, nullptr},
    {"mirrors under right to left", 1, CUI_JOB_FAILED, 0.012f,
     "expected x = 412, got 388 (padding not mirrored)"},
    {"text", 0, CUI_JOB_PENDING, 0.0f, nullptr},
    {"shapes Persian", 1, CUI_JOB_PASSED, 0.210f, nullptr},
    {"ellipsis keeps whole characters", 1, CUI_JOB_PASSED, 0.003f, nullptr},
    {"bidi brackets", 1, CUI_JOB_SKIPPED, -1, nullptr},
    {"renderer", 0, CUI_JOB_PENDING, 0.0f, nullptr},
    {"software", 1, CUI_JOB_PENDING, 0.0f, nullptr},
    {"rounded corners", 2, CUI_JOB_PASSED, 0.031f, nullptr},
    {"soft shadows", 2, CUI_JOB_RUNNING, -1, nullptr},
    {"OpenGL", 1, CUI_JOB_PENDING, -1, nullptr},
    {"atlas growth", 2, CUI_JOB_PENDING, -1, nullptr},
    {"slow gradient path", 2, CUI_JOB_PASSED, 1.42f, nullptr},
};

void devtools2_tests(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 760;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::TestExplorerOptions options{};
        options.height = 500;
        ccui::test_explorer(ui, "tests", tx_items,
                            static_cast<int>(sizeof tx_items / sizeof tx_items[0]), &options);
    }
}

static const char* const st_source_one[] = {
    "function total(cart) {", "  let sum = 0;", "  for (const item of cart.items) {",
    "    sum += item.price * item.qty;", "  }", "  return sum;"};
static const char* const st_source_two[] = {
    "export function checkout(user) {", "  const cart = carts.get(user.id);",
    "  const amount = total(cart);", "  return charge(user, amount);"};
static const cui_stack_frame st_frames[] = {
    {"total", "src/cart.js", 3, 29, false, st_source_one, 6, 1},
    {"checkout", "src/checkout.js", 3, 18, false, st_source_two, 4, 1},
    {"handle", "node_modules/express/lib/router/layer.js", 95, 5, true, nullptr, 0, 0},
    {"next", "node_modules/express/lib/router/route.js", 149, 13, true, nullptr, 0, 0},
    {"dispatch", "node_modules/express/lib/router/index.js", 284, 15, true, nullptr, 0, 0},
    {"onRequest", "src/server.js", 41, 9, false, nullptr, 0, 0},
};

void devtools2_stack(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 760;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::StackTraceOptions options{};
        options.title = "TypeError";
        options.message = "Cannot read properties of undefined (reading 'items')";
        options.lang = "js";
        ccui::stack_trace(ui, "trace", st_frames, 6, &options);
    }
}

static int rq_method = 1;
static char rq_url[256] = "https://api.example.com/v1/orders?status=open&limit=20";
static cui_kv_pair rq_params[8];
static int rq_n = -1;

void devtools2_request(ccui::ContextRef ui) {
    if (rq_n < 0) rq_n = ccui::url_params(rq_url, rq_params, 8);
    cui_box column{};
    column.gap = 12;
    column.width = CUI_FILL;
    column.max_width = 760;
    {
        auto column_scope = ccui::column(ui, column);
        const ccui::RequestBarResult result =
            ccui::request_bar(ui, "req", rq_method, rq_url, sizeof rq_url);
        if (result.changed) rq_n = ccui::url_params(rq_url, rq_params, 8);
        if (ccui::kv_editor(ui, "params", rq_params, rq_n, 8)) {
            ccui::url_set_params(rq_url, sizeof rq_url, rq_params, rq_n);
        }
        ccui::response_status(ui, 201, 0.142, 18400);
    }
}

static float up_api[90];
static float up_web[90];
static float up_db[90];
static float up_cdn[90];

void devtools2_uptime(ccui::ContextRef ui) {
    static bool init = false;
    if (!init) {
        init = true;
        for (int i = 0; i < 90; ++i) {
            up_api[i] = 1;
            up_web[i] = 1;
            up_db[i] = 1;
            up_cdn[i] = i < 20 ? -1.0f : 1.0f;
            if (i % 17 == 5) up_api[i] = 0.9985f;
            if (i == 61) up_api[i] = 0.962f;
            if (i == 44) up_web[i] = 0.93f;
            if (i % 23 == 9) up_db[i] = 0.995f;
            if (i == 88) up_db[i] = 0.97f;
        }
    }
    static const char* names[] = {"API", "Website", "Database", "CDN"};
    const cui_uptime_service services[] = {
        {names[0], up_api, 90},
        {names[1], up_web, 90},
        {names[2], up_db, 90},
        {names[3], up_cdn, 90},
    };
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 860;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::UptimeOptions options{};
        options.last_day = cui_date{2026, 11, 9};
        ccui::uptime(ui, "status", services, 4, &options);
    }
}

static float th_info[96];
static float th_warn[96];
static float th_err[96];
static double th_s0 = 1794240000 + 3600 * 5;
static double th_s1 = 1794240000 + 3600 * 7.5;

void devtools2_histogram(ccui::ContextRef ui) {
    static bool init = false;
    if (!init) {
        init = true;
        for (int i = 0; i < 96; ++i) {
            const double x = i / 96.0;
            th_info[i] = static_cast<float>(120 + 80 * std::sin(x * 6.28 * 2) + (i * 37 % 23));
            th_warn[i] = static_cast<float>(12 + (i * 13 % 9) + (i > 60 && i < 70 ? 40 : 0));
            th_err[i] = static_cast<float>((i * 7 % 5) + (i > 62 && i < 67 ? 30 : 0));
        }
    }
    const cui_histogram_series series[] = {
        {"Info", th_info, CUI_TONE_INFO},
        {"Warning", th_warn, CUI_TONE_WARNING},
        {"Error", th_err, CUI_TONE_DANGER},
    };
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 900;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::TimeHistogramOptions options{};
        options.utc = true;
        options.height = 150;
        ccui::time_histogram(ui, "logs", 1794240000, 900, 96, series, 3, th_s0, th_s1, &options);
    }
}

static const cui_coverage_file cv_files[] = {
    {"src/core/layout.c", 1840, 1702, 620, 541, 88, 86},
    {"src/core/state.c", 420, 401, 96, 90, 31, 31},
    {"src/core/draw.c", 960, 610, 300, 160, 54, 40},
    {"src/text/shape.c", 2210, 1490, 802, 411, 120, 88},
    {"src/text/atlas.c", 640, 598, 140, 131, 30, 30},
    {"src/render/gl.c", 1300, 410, 260, 60, 70, 22},
    {"src/render/software.c", 2400, 2210, 900, 799, 140, 136},
    {"src/main.c", 120, 120, 10, 10, 4, 4},
};

void devtools2_coverage(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 820;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::CoverageOptions options{};
        options.height = 372;
        ccui::coverage(ui, "cov", cv_files, 8, &options);
    }
}

static const char* const bl_lines[] = {
    "#include \"cui_internal.h\"",
    "",
    "/* the width a component asks for */",
    "static float measure(cui_node *n) {",
    "    float w = n->pad[1] + n->pad[3];",
    "    for (int c = n->first; c >= 0; c = next(c))",
    "        w += width_of(c) + n->gap;",
    "    return w - n->gap;",
    "}",
    "",
    "void cui__layout(cui_ctx *ui) {",
    "    for (int i = 0; i < ui->node_count; i++)",
    "        measure(&ui->nodes[i]);",
    "    place(ui, 0);  /* the root */",
    "}",
};
static const int bl_commit[] = {0, 0, 1, 1, 2, 2, 2, 1, 1, 0, 3, 3, 4, 3, 3};
static const cui_blame_commit bl_commits[] = {
    {"a1b2c3d4e5", "Maya Okafor", "First layout pass", 1730000000},
    {"b2c3d4e5f6", "Jonas Berg", "Measure: count padding once", 1760000000},
    {"c3d4e5f6a7", "Priya Nair", "Gaps between children", 1790000000},
    {"d4e5f6a7b8", "Omid Saadat", "Layout entry point", 1793000000},
    {"e5f6a7b8c9", "Aiko Tanaka", "Measure every node", 1794100000},
};

void devtools2_blame(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 900;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::BlameOptions options{};
        options.lang = "c";
        options.now = 1794211200;
        options.height = 320;
        options.first_line = 120;
        ccui::blame(ui, "blame", bl_lines, bl_commit, 15, bl_commits, 5, &options);
    }
}

static cui_feature_flag ff_flags[] = {
    {"new-checkout", "Single-page checkout with saved cards", {true, true, false}, {0, 25, 0}},
    {"dark-mode-default", "Start new accounts in dark mode", {true, false, false}, {}},
    {"search-v2", "Ranked search with typo tolerance", {true, true, true}, {0, 100, 5}},
    {"export-pdf", "Export reports as PDF", {false, false, false}, {}},
};

void devtools2_flags(ccui::ContextRef ui) {
    static const char* envs[] = {"Development", "Staging", "Production"};
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 860;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::feature_flags(ui, "flags", ff_flags, 4, envs, 3);
    }
}

static const cui_api_param ax_params_id[] = {
    {"id", "path", "string", true, "The user's id"},
    {"fields", "query", "string", false, "Comma separated fields to return"},
};
static const cui_api_param ax_params_list[] = {
    {"limit", "query", "integer", false, "At most this many, default 20"},
    {"cursor", "query", "string", false, "From a previous page"},
};
static const cui_api_endpoint ax_endpoints[] = {
    {"GET", "/users", "List users", "Users", false, ax_params_list, 2},
    {"POST", "/users", "Create a user", "Users", false, nullptr, 0},
    {"GET", "/users/{id}", "Get a user", "Users", false, ax_params_id, 2},
    {"PATCH", "/users/{id}", "Update a user", "Users", false, ax_params_id, 1},
    {"DELETE", "/users/{id}", "Delete a user", "Users", false, ax_params_id, 1},
    {"GET", "/orders", "List orders", "Orders", false, ax_params_list, 2},
    {"PUT", "/orders/{id}/status", "Set an order's status", "Orders", false, nullptr, 0},
    {"GET", "/v1/orders", "List orders (old)", "Orders", true, nullptr, 0},
};
static int ax_sel = 2;

void devtools2_api(ccui::ContextRef ui) {
    cui_box column{};
    column.gap = 10;
    column.width = CUI_FILL;
    column.max_width = 820;
    {
        auto column_scope = ccui::column(ui, column);
        ccui::ApiExplorerOptions options{};
        options.selected = &ax_sel;
        ccui::api_explorer(ui, "api", ax_endpoints, 8, &options);
    }
}

void page_devtools2(ccui::ContextRef ui) {
    section(ui, "Test explorer",
            "Suites fold; hover a row to run it; filter by status or name.");
    devtools2_tests(ui);
    section(ui, "Stack trace",
            "Library frames fold; a frame with source opens; copy the trace.");
    devtools2_stack(ui);
    section(ui, "Blame",
            "Hover the gutter to mark a commit's lines; click it to open the commit.");
    devtools2_blame(ui);
    section(ui, "Coverage", "Folders sum up their files; click a column to sort.");
    devtools2_coverage(ui);
    section(ui, "Regex tester", "Matches and groups are marked as you type.");
    devtools2_regex(ui);
    section(ui, "HTTP request bar", "The parameters table and the URL stay in step.");
    devtools2_request(ui);
    section(ui, "API explorer", "Click an endpoint for its parameters.");
    devtools2_api(ui);
    section(ui, "Feature flags", "A switch per environment; click a share to change it.");
    devtools2_flags(ui);
    section(ui, "Uptime", "One bar per day; hover for the day.");
    devtools2_uptime(ui);
    section(ui, "Time histogram", "Drag to select a range; click to clear it.");
    devtools2_histogram(ui);
}

/* ---- instruments --------------------------------------------------------- */

/* one dose of caffeine `t` hours after it, in mg: absorbed in about 45 minutes,
 * then a half-life of five hours */
float instrument_dose(double t) {
    if (t <= 0) return 0.0f;
    const double ke = std::log(2.0) / 5.0;
    const double ka = std::log(2.0) / 0.25;
    return static_cast<float>(95 * ka / (ka - ke) * (std::exp(-ke * t) - std::exp(-ka * t)));
}

void page_instruments(ccui::ContextRef ui) {
    static double cups[8] = {8, 10.75, 12.25};
    static int count = 3;
    static int selected = 2;
    static float curve[8][97];

    double peak = 0, peak_at = 6, bed = 0;
    for (int k = 0; k < 97; ++k) {
        const double at = 6 + 24.0 * k / 96;
        double total = 0;
        for (int c = 0; c < count; ++c) {
            curve[c][k] = instrument_dose(at - cups[c]);
            total += curve[c][k];
        }
        if (total > peak) {
            peak = total;
            peak_at = at;
        }
    }
    for (int c = 0; c < count; ++c) bed += instrument_dose(23 - cups[c]);

    char peak_text[32], peak_mg[16], peak_time[16], bed_text[32], big[16], cups_text[8];
    std::snprintf(peak_text, sizeof peak_text, "PEAK %.0f MG", peak);
    std::snprintf(peak_mg, sizeof peak_mg, "%.0f", peak);
    std::snprintf(peak_time, sizeof peak_time, "%02d:%02d", static_cast<int>(peak_at),
                  static_cast<int>(std::lround((peak_at - static_cast<int>(peak_at)) * 60)) % 60);
    std::snprintf(bed_text, sizeof bed_text, "%.0f MG STILL IN YOU", bed);
    std::snprintf(big, sizeof big, "%.0f", bed);
    if (count >= 5)
        std::snprintf(cups_text, sizeof cups_text, "5+");
    else
        std::snprintf(cups_text, sizeof cups_text, "%d", count);

    section(ui, "Readouts",
            "A label, a value with its unit, and a line of context, in the monospaced font.");
    cui_box readout_row{};
    readout_row.gap = 40;
    readout_row.wrap = true;
    readout_row.align = CUI_ALIGN_END;
    {
        auto row_scope = ccui::row(ui, readout_row);

        ccui::ReadoutOptions bed_readout{};
        bed_readout.unit = "MG";
        bed_readout.size = CUI_SIZE_LG;
        bed_readout.accent = bed > 50;
        bed_readout.detail = bed > 50 ? "OVER THE 50 MG LINE" : "UNDER THE 50 MG LINE";
        ccui::readout(ui, "AT BED", big, &bed_readout);

        ccui::ReadoutOptions peak_readout{};
        peak_readout.unit = "MG";
        peak_readout.detail = peak_time;
        ccui::readout(ui, "PEAK", peak_mg, &peak_readout);

        ccui::ReadoutOptions cups_readout{};
        cups_readout.size = CUI_SIZE_SM;
        cups_readout.detail = "95 MG EACH";
        ccui::readout(ui, "CUPS", cups_text, &cups_readout);
    }

    section(ui, "Dot-matrix chart and event track",
            "Drag a cup along the axis, click the chart to add one, double-click a cup to remove it.");
    ccui::DotSeries series[8];
    for (int c = 0; c < count; ++c)
        series[c] = ccui::DotSeries{curve[c], nullptr, c == selected};
    ccui::ChartAnnotation notes[3] = {
        {CUI_ANNOTATION_Y, 0, 50, "50", nullptr, false},
        {CUI_ANNOTATION_X, 23, 0, "BED 23:00", bed_text, false},
        {CUI_ANNOTATION_X, peak_at, 0, peak_text, peak_time, false},
    };
    cui_box plot{};
    plot.width = CUI_FILL;
    plot.gap = 0;
    {
        auto plot_scope = ccui::column(ui, plot);

        ccui::DotChartOptions chart{};
        chart.height = 240;
        chart.x_min = 6;
        chart.x_max = 30;
        chart.x_units = CUI_AXIS_HOURS;
        chart.min = 0;
        chart.max = 260;
        chart.unit = "MG";
        chart.no_axis = true;
        chart.annotations = notes;
        chart.annotation_count = count ? 3 : 1;
        const ccui::DotChartResult r = ccui::dot_chart(ui, "caffeine", series, count, 97, &chart);
        if (r.clicked && count < 8) {
            const double at_time = std::floor(r.x * 4 + 0.5) / 4;
            int at = count++;
            while (at > 0 && cups[at - 1] > at_time) {
                cups[at] = cups[at - 1];
                --at;
            }
            cups[at] = at_time;
            selected = at;
        }

        ccui::EventTrackOptions track{};
        track.step = 0.25;
        track.units = CUI_AXIS_HOURS;
        track.label_step = 6;
        track.selected = &selected;
        ccui::event_track(ui, "cups", cups, count, 8, 6, 30, &track);
    }

    section(ui, "Dot-matrix display", "Text in a 5 by 7 dot font; a long line can scroll.");
    ccui::DotDisplayOptions display{};
    display.pitch = 3;
    display.accent = bed > 50;
    ccui::dot_display(ui, bed > 50 ? "OVER THE LINE AT BEDTIME" : "UNDER THE LINE AT BEDTIME",
                      &display);
}

/* ---- creative controls ----------------------------------------------- */

void page_creative(ccui::ContextRef ui) {
    static const char* const tag_names[] = {"Pending", "In progress", "Submitted", "In review",
                                            "Success", "Failed",     "Expired"};
    static bool tag_gone[7] = {};
    static float coffee = 0.37f;
    static float train = 0.8f;
    static float hue = 190;
    static float kelvin = 5600;
    static float opacity = 0.72f;
    static bool picking = false;
    static int variations = 3;
    static int generated = 0;
    static cui_color palette[5] = {/* plain initializers: a static array cannot hold CUI_RGB's compound literals in MSVC */
                                   {0xee, 0xf0, 0xf5, 255},
                                   {0x5c, 0x63, 0x70, 255},
                                   {0x37, 0xc6, 0xd0, 255},
                                   {0x1f, 0x3a, 0x5f, 255},
                                   {0xf2, 0xbd, 0x68, 255}};
    static bool locked[5] = {};
    static std::uint32_t palette_seed = 7;
    static int aspect = 1;
    static int background = 0;
    static int format = 0;
    static int saved_as = -1;
    static std::uint32_t seed = 1234567890u;
    static bool seed_fixed = false;

    section(ui, "Status tag",
            "An icon, a label and a tinted fill for each state. Click a small tag to remove it.");
    cui_box tags{};
    tags.gap = 8;
    tags.wrap = true;
    {
        auto tags_scope = ccui::row(ui, tags);
        for (int k = 0; k < 7; ++k)
            ccui::status_tag(ui, tag_names[k], static_cast<cui_tag_status>(k));
    }

    cui_box removable{};
    removable.gap = 6;
    removable.wrap = true;
    removable.align = CUI_ALIGN_CENTER;
    {
        auto removable_scope = ccui::row(ui, removable);
        bool any = false;
        for (int k = 0; k < 7; ++k) {
            if (tag_gone[k]) continue;
            any = true;
            ccui::StatusTagOptions tag{};
            tag.size = CUI_SIZE_SM;
            tag.removable = true;
            if (ccui::status_tag(ui, tag_names[k], static_cast<cui_tag_status>(k), &tag))
                tag_gone[k] = true;
        }
        if (!any) {
            ccui::ButtonOptions back{};
            back.size = CUI_SIZE_SM;
            back.variant = CUI_BUTTON_GHOST;
            if (ccui::button(ui, "Bring them back", &back))
                for (bool& gone : tag_gone) gone = false;
        }
    }

    section(ui, "Ratio slider",
            "Two named parts with a bar between them. Drag it or use the arrow keys (Shift for "
            "steps of ten).");
    cui_box ratios{};
    ratios.gap = 12;
    ratios.width = CUI_FILL;
    {
        auto ratios_scope = ccui::column(ui, ratios);

        ccui::RatioSliderOptions coffee_opts{};
        coffee_opts.tone = CUI_TONE_WARNING;
        ccui::ratio_slider(ui, "COFFEE", "MILK", coffee, &coffee_opts);

        ccui::RatioSliderOptions train_opts{};
        train_opts.tone = CUI_TONE_INFO;
        ccui::ratio_slider(ui, "TRAIN", "TEST", train, &train_opts);
    }

    section(ui, "Gradient and step sliders",
            "The track is the value: a hue, a white balance, an opacity. Step sliders snap to a "
            "few stops.");
    cui_box sliders{};
    sliders.dir = CUI_GRID;
    sliders.columns = 2;
    sliders.min_column_width = 260;
    sliders.gap = 12;
    sliders.width = CUI_FILL;
    {
        auto sliders_scope = ccui::box(ui, sliders);

        ccui::GradientSliderOptions hue_opts{};
        hue_opts.swatch = true;
        ccui::gradient_slider(ui, "Hue", hue, 0, 360, &hue_opts);

        {
            ccui::GradientSliderOptions white{};
            white.track = CUI_GRADIENT_TEMPERATURE;
            white.step = 100;
            white.tool = CUI_ICON_TARGET;
            white.tool_tooltip = "Pick from image";
            white.tool_on = picking;
            if (ccui::gradient_slider(ui, "White balance", kelvin, 2500, 10000, &white) &
                CUI_WELL_ACTION)
                picking = !picking;
        }

        ccui::GradientSliderOptions opacity_opts{};
        opacity_opts.track = CUI_GRADIENT_OPACITY;
        opacity_opts.color = CUI_RGB(0x2bb8a6);
        ccui::gradient_slider(ui, "Opacity", opacity, 0, 1, &opacity_opts);

        char made[48];
        std::snprintf(made, sizeof made, "%d \xc2\xb7 generated %d times", variations, generated);
        ccui::StepSliderOptions steps{};
        steps.tool = CUI_ICON_REFRESH_CW;
        steps.tool_tooltip = "Generate";
        steps.value = generated ? made : nullptr;
        if (ccui::step_slider(ui, "Variations", variations, 1, 4, &steps) & CUI_WELL_ACTION)
            generated++;
    }

    section(ui, "Palette strip", "Click a swatch to lock it, then shuffle the rest.");
    {
        ccui::PaletteStripOptions swatches{};
        swatches.seed = &palette_seed;
        swatches.value = "Click a swatch to lock it";
        ccui::palette_strip(ui, "Color palette", palette, locked, 5, &swatches);
    }

    section(ui, "Aspect ratio, options and seed",
            "Each ratio drawn as its own shape, a choice with the action it feeds, and a seed "
            "that rolls.");
    cui_box pickers{};
    pickers.gap = 12;
    pickers.width = CUI_FILL;
    {
        auto pickers_scope = ccui::column(ui, pickers);

        ccui::AspectPickerOptions ratio{};
        ratio.custom = true;
        ccui::aspect_picker(ui, "Aspect ratio", aspect, &ratio);

        cui_box option_grid{};
        option_grid.dir = CUI_GRID;
        option_grid.columns = 2;
        option_grid.min_column_width = 260;
        option_grid.gap = 12;
        option_grid.width = CUI_FILL;
        {
            auto option_scope = ccui::box(ui, option_grid);
            static const char* const backgrounds[] = {"hidden", "visible"};
            static const char* const formats[] = {"png", "jpg", "webp"};
            static const char* const sizes[] = {"2.4 MB", "640 KB", "410 KB"};

            ccui::OptionActionOptions background_opts{};
            background_opts.tooltip = "Cut out";
            background_opts.value = "erase";
            ccui::option_action(ui, "Background", backgrounds, 2, background, CUI_ICON_SCISSORS,
                                &background_opts);

            char saved[32];
            std::snprintf(saved, sizeof saved, "saved, %s", sizes[format]);
            ccui::OptionActionOptions save_options{};
            save_options.tooltip = "Download";
            save_options.value = saved_as == format ? saved : sizes[format];
            if (ccui::option_action(ui, "Save as", formats, 3, format, CUI_ICON_DOWNLOAD,
                                    &save_options) &
                CUI_WELL_ACTION)
                saved_as = format;
        }

        ccui::SeedFieldOptions seed_opts{};
        seed_opts.value = seed_fixed ? "Same image every run" : "Random each run";
        ccui::seed_field(ui, "Seed", seed, seed_fixed, &seed_opts);
    }
}

/* ---- canvas and bars ------------------------------------------------------- */

/* a picture for the result card, made here: a sky, a low sun and soft hills */
/* the texture belongs to one context, so it lives in that context's state store, freed with it;
 * a cache keyed by the context's address could hand a new context at the same address a
 * texture from one already destroyed */
cui_texture canvas_picture(ccui::ContextRef ui) {
    constexpr cui_id kPictureId = 0xCA9A5B1Cu; /* a fixed id: the picture is shared by every page that shows it */
    ccui::Texture& held = ccui::state<ccui::Texture>(ui, kPictureId);
    if (held) return held.get();

    constexpr int W = 288, H = 360;
    static unsigned char px[W * H * 4];
    static const float hills[3][4] = {{0.18f, 1.04f, 0.54f, 0.26f},
                                      {0.92f, 1.08f, 0.53f, 0.26f},
                                      {0.5f, 1.18f, 0.64f, 0.28f}};
    static const float tint[3][3] = {{238, 143, 120}, {184, 96, 106}, {122, 63, 82}};
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            float acc[3] = {0, 0, 0};
            for (int s = 0; s < 4; s++) { /* four samples a pixel, for smooth edges */
                const float fx = static_cast<float>(x) + 0.25f + 0.5f * static_cast<float>(s & 1);
                const float fy = static_cast<float>(y) + 0.25f + 0.5f * static_cast<float>(s >> 1);
                const float v = fy / H;
                const float k = v < 0.48f ? v / 0.48f : (v - 0.48f) / 0.52f;
                float c[3];
                if (v < 0.48f) {
                    c[0] = 118 + 67 * k;
                    c[1] = 169 + 43 * k;
                    c[2] = 236 + 10 * k;
                } else {
                    c[0] = 185 + 57 * k;
                    c[1] = 212 + 5 * k;
                    c[2] = 246 - 43 * k;
                }
                const float dx = fx - W * 0.66f;
                const float dy = fy - H * 0.32f;
                const float d = std::sqrt(dx * dx + dy * dy) / W;
                float sun = d < 0.08f ? 1.0f : d < 0.24f ? 0.55f * (1 - (d - 0.09f) / 0.15f) : 0.0f;
                if (sun > 1) sun = 1;
                c[0] += (255 - c[0]) * sun;
                c[1] += (247 - c[1]) * sun;
                c[2] += (236 - c[2]) * sun;
                for (int h = 0; h < 3; h++) {
                    const float ex = (fx / W - hills[h][0]) / hills[h][2];
                    const float ey = (v - hills[h][1]) / hills[h][3];
                    if (ex * ex + ey * ey < 1) {
                        c[0] = tint[h][0];
                        c[1] = tint[h][1];
                        c[2] = tint[h][2];
                    }
                }
                for (int i = 0; i < 3; i++) acc[i] += c[i] * 0.25f;
            }
            unsigned char* p = &px[(y * W + x) * 4];
            p[0] = static_cast<unsigned char>(acc[0]);
            p[1] = static_cast<unsigned char>(acc[1]);
            p[2] = static_cast<unsigned char>(acc[2]);
            p[3] = 255;
        }
    }
    held = ccui::Texture(ui, W, H, px);
    return held.get();
}

void page_canvas(ccui::ContextRef ui) {
    section(ui, "Grouped toolbar",
            "Raised groups in one pill, an inset set of modes and a primary action. Narrow the "
            "window and the end folds into the \xe2\x80\x9cmore\xe2\x80\x9d menu.");
    static bool numbers = true;
    static bool bold = false;
    static bool italic = false;
    static int mode = 0;
    static const char* const modes[] = {CUI_ICON_MOVE, CUI_ICON_SQUARE_PEN, CUI_ICON_TYPE};
    static const char* const mode_names[] = {"Move", "Draw", "Text"};
    {
        ccui::ToolbarOptions tools{};
        tools.style = CUI_TOOLBAR_GROUPED;
        auto toolbar_scope = ccui::toolbar(ui, "canvas-tools", &tools);

        {
            auto group_scope = ccui::toolbar_group(ui);
            ccui::ToolOptions undo{};
            undo.tooltip = "Undo";
            undo.shortcut = "Ctrl Z";
            ccui::toolbar_button(ui, CUI_ICON_UNDO_2, &undo);

            ccui::ToolOptions redo{};
            redo.tooltip = "Redo";
            redo.shortcut = "Ctrl Shift Z";
            ccui::toolbar_button(ui, CUI_ICON_REDO_2, &redo);
        }

        {
            auto group_scope = ccui::toolbar_group(ui);
            ccui::ToolOptions digits{};
            digits.label = "123";
            digits.tooltip = "Numbers";
            digits.toggle = &numbers;
            ccui::toolbar_button(ui, nullptr, &digits);

            ccui::ToolOptions bold_tool{};
            bold_tool.tooltip = "Bold";
            bold_tool.toggle = &bold;
            ccui::toolbar_button(ui, CUI_ICON_BOLD, &bold_tool);

            ccui::ToolOptions italic_tool{};
            italic_tool.tooltip = "Italic";
            italic_tool.toggle = &italic;
            ccui::toolbar_button(ui, CUI_ICON_ITALIC, &italic_tool);

            ccui::ToolbarRadioOptions mode_opts{};
            mode_opts.labels = mode_names;
            ccui::toolbar_radio(ui, "mode", modes, 3, mode, &mode_opts);
        }

        ccui::ToolOptions generate{};
        generate.tooltip = "Generate";
        ccui::toolbar_primary(ui, CUI_ICON_SPARKLES, &generate);
    }

    section(ui, "Format bar",
            "Color, bold, underline, link, the text style (each previewed at its size), "
            "alignment and lists. Delete asks first.");
    static cui_text_format text_format = {CUI_TONE_ROSE,  true,  false, false, 0,
                                          44,            CUI_FORMAT_ALIGN_LEFT,
                                          CUI_FORMAT_LIST_NONE};
    static int deleted = 0;
    {
        const int flags = ccui::format_bar(ui, "format", text_format);
        if (flags & CUI_FORMAT_DELETE) deleted++;
        if (flags & CUI_FORMAT_LINK) text_format.link = !text_format.link;

        char note[64];
        if (deleted)
            std::snprintf(note, sizeof note, "Deleted %d time%s.", deleted, deleted == 1 ? "" : "s");
        ccui::muted(ui, deleted ? note
                                : "The bar edits one struct; the app applies it to the selection.");
    }

    section(ui, "Live cursors and canvas controls",
            "Three people on one canvas: their pointers glide to where they move, one talks, one "
            "has a node selected. The rail zooms in steps; click the percentage to reset.");
    static cui_node_view view = {10, 6, 1};
    static float nodes[3][2] = {{36, 64}, {36, 206}, {330, 124}};
    static bool grid = true;
    static bool layers = false;
    {
        cui_live_user collaborators[3] = {};
        collaborators[0].name = "Paul";
        collaborators[0].tone = CUI_TONE_WARNING;
        collaborators[0].speaking = true;
        collaborators[1].name = "Kate";
        collaborators[1].tone = CUI_TONE_INFO;
        collaborators[1].says = "Bumping steps to 40?";
        collaborators[2].name = "Mario";
        collaborators[2].tone = CUI_TONE_ROSE;

        /* the app would send positions from the network; here each person picks a new spot
         * every couple of seconds */
        const double now = ccui::time(ui);
        for (int k = 0; k < 3; k++) {
            const auto step = static_cast<unsigned>(now / (1.6 + 0.4 * k));
            const unsigned h = step * 2654435761u + static_cast<unsigned>(k) * 40503u;
            collaborators[k].x = 60.0f + static_cast<float>(h % 420);
            collaborators[k].y = 60.0f + static_cast<float>((h >> 12) % 220);
            if (k == 1) collaborators[k].says = (step % 3) ? "Bumping steps to 40?" : nullptr;
        }
        ccui::request_wakeup(ui, 0.4f);

        cui_canvas_toggle toggles[] = {{CUI_ICON_EYE, "Show grid", &grid},
                                       {CUI_ICON_LAYERS, "Layers", &layers}};

        cui_box stage{};
        stage.dir = CUI_STACK;
        stage.width = CUI_FILL;
        stage.height = CUI_PX(360);
        stage.radius = 14;
        stage.clip = true;
        {
            auto stage_scope = ccui::box(ui, stage);

            cui_node_editor_opts graph{};
            graph.height = CUI_PX(360);
            graph.no_grid = !grid;
            if (cui_node_editor_begin_ex(ui.get(), "canvas-graph", &view, &graph)) {
                static const char* titles[3] = {"Positive", "Negative", "Generate"};
                static const char* bodies[3] = {
                    "A black bear, minimalist style, soft gradients", "No text, no people",
                    "Steps 30 \xc2\xb7 dpm++ 2M"};

                for (int i = 0; i < 3; i++) {
                    cui_node_opts node{};
                    node.width = 184;
                    cui_node_begin_ex(ui.get(), i, &nodes[i][0], &nodes[i][1], titles[i], &node);

                    cui_pin_opts pin{};
                    pin.type = 1;
                    if (i < 2) {
                        cui_node_output_ex(ui.get(), i + 1, i == 0 ? "Prompt" : "Avoid", &pin);
                    } else {
                        cui_node_input_ex(ui.get(), 3, "Prompt", &pin);
                        cui_node_input_ex(ui.get(), 4, "Avoid", &pin);
                    }

                    cui_node_content_begin(ui.get());
                    ccui::TextOptions body{};
                    body.size = 12;
                    body.color = CUI_COLOR_TEXT_SECONDARY;
                    ccui::text(ui, bodies[i], &body);
                    cui_node_content_end(ui.get());

                    cui_node_end(ui.get());

                    if (i == 2) {
                        ccui::SelectionRingOptions ring{};
                        ring.name = "Paul";
                        ccui::selection_ring(ui, ccui::color_of(ui, CUI_COLOR_WARNING), &ring);
                    }
                }
                cui_node_link(ui.get(), 1, 1, 3);
                cui_node_link(ui.get(), 2, 2, 4);
                cui_node_editor_end(ui.get());
            }

            cui_rect bounds{nodes[0][0], nodes[0][1], nodes[2][0] + 184 - nodes[0][0], 290};
            ccui::CanvasControlsOptions zoom{};
            zoom.content = bounds;
            zoom.toggles = toggles;
            zoom.toggle_count = 2;
            ccui::canvas_controls(ui, "canvas-zoom", view, &zoom);

            ccui::LiveCursorsOptions cursors{};
            cursors.view = &view;
            ccui::live_cursors(ui, "canvas-people", collaborators, 3, &cursors);

            cui_box here{};
            here.pad = 12;
            {
                auto here_scope = ccui::box(ui, here);
                ccui::presence_pill(ui, "canvas-here", collaborators, 3);
            }
        }
    }

    section(ui, "Board",
            "Ideas placed freely and joined by lines. Drag an idea to move it, its edges to "
            "resize it; drag the empty canvas to pan, Shift and drag to select several. Pull a "
            "line from the handles of an idea onto another, or onto empty space for a new idea; "
            "double-click empty space for one too. Click a title or a line's label to edit it "
            "(select a line to label it); right-click for a menu, Alt and the arrows walk along "
            "the lines, Delete removes the selection.");
    {
        enum { IDEAS = 16, LINKS = 32 };
        typedef struct {
            cui_rect rect;
            char title[48];
            const char* note;
            cui_tone tone;
            bool alive;
        } idea;
        static const idea start_ideas[5] = {
            {{250, 120, 180, 0}, "Weekend trip", "Two nights, by train", CUI_TONE_ACCENT, true},
            {{20, 24, 170, 0}, "Where", "Lake or mountains?", CUI_TONE_INFO, true},
            {{20, 220, 170, 0}, "Packing", nullptr, CUI_TONE_TEAL, true},
            {{500, 24, 170, 0}, "Budget", "About 400 for two", CUI_TONE_WARNING, true},
            {{480, 230, 230, 0}, "Ask Kate about the cabin", nullptr, CUI_TONE_NEUTRAL, true},
        };
        static const int start_links[4][3] = {{1, 0, 1}, {2, 0, 2}, {3, 0, 3}, {4, 3, 4}};
        static idea ideas[IDEAS];
        static int links[LINKS][3], link_n, next_link, idea_n;
        static char notes[LINKS + 1][32];   /* each line's label, by link id */
        static bool boots = true, jacket, camera, started;
        static ccui::NodeView board_view = {10, 10, 1};
        ccui::ButtonOptions again_opts{};
        again_opts.variant = CUI_BUTTON_OUTLINE;
        again_opts.icon = CUI_ICON_ROTATE_CCW;
        const bool again = ccui::button(ui, "Start over", &again_opts);
        if (!started || again) {
            std::memset(ideas, 0, sizeof ideas);
            std::memcpy(ideas, start_ideas, sizeof start_ideas);
            idea_n = 5;
            std::memcpy(links, start_links, sizeof start_links);
            link_n = 4;
            next_link = 5;
            std::memset(notes, 0, sizeof notes);
            std::snprintf(notes[1], sizeof notes[1], "decide first");
            started = true;
        }
        cui_box board_box{};
        board_box.dir = CUI_STACK;
        board_box.width = CUI_FILL;
        board_box.height = CUI_PX(360);
        {
            auto board_box_scope = ccui::box(ui, board_box);
            ccui::BoardOptions board_opts{};
            board_opts.height = CUI_PX(360);
            {
                auto board_scope = ccui::board(ui, "board-trip", board_view, &board_opts);
                if (board_scope) {
                    int id;   /* deletions first, so a deleted idea is not built in this frame */
                    while (ccui::board_item_deleted(ui, id))
                        if (id >= 0 && id < IDEAS) ideas[id].alive = false;
                    while (ccui::board_link_removed(ui, id))
                        for (int k = 0; k < link_n; k++)
                            if (links[k][0] == id) {
                                std::memcpy(links[k], links[--link_n], sizeof links[k]);
                                break;
                            }
                    for (int i = 0; i < idea_n; i++) {
                        idea* d = &ideas[i];
                        if (!d->alive) continue;
                        ccui::BoardItemOptions item{};
                        item.tone = d->tone;
                        item.radius = i == 4 ? -1.0f : 0.0f;
                        auto item_scope = ccui::board_item(ui, i, d->rect, &item);
                        if (item_scope) {
                            ccui::InlineEditOptions edit{};
                            edit.width = CUI_FILL;
                            ccui::inline_edit(ui, "##title", d->title, &edit);
                            if (d->note) {
                                ccui::TextOptions note_opts{};
                                note_opts.size = 12;
                                note_opts.color = CUI_COLOR_TEXT_SECONDARY;
                                ccui::text(ui, d->note, &note_opts);
                            }
                            if (i == 2) {
                                ccui::checkbox(ui, "Hiking boots", boots);
                                ccui::checkbox(ui, "Rain jacket", jacket);
                                ccui::checkbox(ui, "Camera", camera);
                            }
                        }
                    }
                    for (int k = 0; k < link_n; k++) {
                        ccui::BoardLinkOptions link{};
                        link.tone = ideas[links[k][2]].tone;
                        link.end_cap = CUI_BOARD_CAP_ARROW;
                        link.dash = links[k][0] == 4 ? CUI_BOARD_DASHED : CUI_BOARD_SOLID;
                        link.label_edit = notes[links[k][0]];
                        link.label_cap = sizeof notes[0];
                        ccui::board_link(ui, links[k][0], links[k][1], links[k][2], &link);
                    }
                    int from, to;
                    float x, y;
                    while (ccui::board_link_created(ui, from, to))
                        if (link_n < LINKS && next_link <= LINKS) {
                            links[link_n][0] = next_link++;
                            links[link_n][1] = from;
                            links[link_n][2] = to;
                            link_n++;
                        }
                    /* a line dropped on empty space, or a double click there: a new idea,
                     * joined to where the line came from */
                    bool dropped;
                    while ((dropped = ccui::board_link_dropped(ui, from, x, y)) ||
                           ccui::board_activated(ui, id, x, y)) {
                        if (!dropped && id >= 0) continue;   /* a double click on an idea */
                        if (idea_n >= IDEAS) continue;
                        idea* d = &ideas[idea_n];
                        std::memset(d, 0, sizeof *d);
                        d->rect = cui_rect{x - 80, y - 20, 160, 0};
                        std::snprintf(d->title, sizeof d->title, "New idea");
                        d->tone = dropped ? ideas[from].tone : CUI_TONE_NEUTRAL;
                        d->alive = true;
                        if (dropped && link_n < LINKS && next_link <= LINKS) {
                            links[link_n][0] = next_link++;
                            links[link_n][1] = from;
                            links[link_n][2] = idea_n;
                            link_n++;
                        }
                        idea_n++;
                    }
                }
            }
            ccui::BoardTarget t{};
            {
                auto menu = ccui::board_menu(ui, "board-trip", t);
                if (menu) {
                    ccui::MenuItemOptions delete_item{};
                    delete_item.icon = CUI_ICON_TRASH_2;
                    ccui::MenuItemOptions new_item{};
                    new_item.icon = CUI_ICON_PLUS;
                    if (t.item >= 0 && ccui::menu_item(ui, "Delete idea", &delete_item)) {
                        ideas[t.item].alive = false;
                        for (int k = link_n - 1; k >= 0; k--)
                            if (links[k][1] == t.item || links[k][2] == t.item) {
                                std::memcpy(links[k], links[--link_n], sizeof links[k]);
                            }
                    }
                    if (t.link >= 0 && ccui::menu_item(ui, "Delete line", &delete_item))
                        for (int k = 0; k < link_n; k++)
                            if (links[k][0] == t.link) {
                                std::memcpy(links[k], links[--link_n], sizeof links[k]);
                                break;
                            }
                    if (t.item < 0 && t.link < 0 &&
                        ccui::menu_item(ui, "New idea here", &new_item) && idea_n < IDEAS) {
                        idea* d = &ideas[idea_n++];
                        std::memset(d, 0, sizeof *d);
                        d->rect = cui_rect{t.x - 80, t.y - 20, 160, 0};
                        std::snprintf(d->title, sizeof d->title, "New idea");
                        d->alive = true;
                    }
                }
            }
            /* fit frames the ideas where they are now; one whose height follows its content
             * counts about 90 tall */
            float fx0 = 1e9f, fy0 = 1e9f, fx1 = -1e9f, fy1 = -1e9f;
            for (int i = 0; i < idea_n; i++) {
                if (!ideas[i].alive) continue;
                const cui_rect r = ideas[i].rect;
                fx0 = std::fminf(fx0, r.x);
                fy0 = std::fminf(fy0, r.y);
                fx1 = std::fmaxf(fx1, r.x + r.w);
                fy1 = std::fmaxf(fy1, r.y + (r.h > 0 ? r.h : 90));
            }
            cui_rect fit = {0, 0, 0, 0};
            if (fx1 > fx0) fit = cui_rect{fx0, fy0, fx1 - fx0, fy1 - fy0};
            ccui::CanvasControlsOptions zoom{};
            zoom.content = fit;
            ccui::canvas_controls(ui, "board-trip-zoom", board_view, &zoom);
        }
    }

    section(ui, "Result card and selection bar",
            "A picture with its status and caption, and its actions in a floating toolbar. Tick "
            "files and a bar slides up; Esc clears.");
    static bool saved = false;
    static int scale = 1;
    static int type = 0;
    static const char* const scales[] = {"1x", "2x", "4x"};
    static const char* const types[] = {"PNG", "JPG", "WEBP"};
    static bool picked[5] = {true, true, true, false, false};
    static const char* names[] = {"hero-dark.png", "hero-light.png", "social-card.png",
                                  "icon-512.png", "thumb@2x.png"};
    static const char* sizes[] = {"2.4 MB", "2.3 MB", "812 KB", "96 KB", "140 KB"};
    static const cui_selection_action acts[] = {{CUI_ICON_MOVE, "Move", CUI_TONE_NEUTRAL},
                                                {CUI_ICON_COPY, "Copy", CUI_TONE_NEUTRAL},
                                                {CUI_ICON_TRASH_2, "Delete", CUI_TONE_DANGER}};
    {
        cui_box result_row{};
        result_row.gap = 28;
        result_row.wrap = true;
        result_row.align = CUI_ALIGN_START;
        result_row.width = CUI_FILL;
        result_row.pad_bottom = 60;
        auto result_scope = ccui::row(ui, result_row);

        cui_box picture_column{};
        picture_column.gap = 10;
        picture_column.align = CUI_ALIGN_CENTER;
        picture_column.min_width = 360; /* room for the whole action bar */
        {
            auto column_scope = ccui::column(ui, picture_column);

            ccui::ResultCardOptions card{};
            card.caption = "Minimal illustration, soft gradients and smooth shapes against a clear sky";
            card.badge = "Done in 4.2 s";
            card.image_w = 288;
            card.image_h = 360;
            card.width = CUI_PX(344);
            ccui::result_card(ui, "canvas-result", canvas_picture(ui), "Final result", &card);

            ccui::ToolbarOptions floating{};
            floating.style = CUI_TOOLBAR_FLOATING;
            auto actions_scope = ccui::toolbar(ui, "canvas-result-actions", &floating);

            ccui::ToolOptions expand{};
            expand.tooltip = "Expand";
            ccui::toolbar_button(ui, CUI_ICON_MAXIMIZE_2, &expand);

            ccui::ToolOptions bookmark{};
            bookmark.tooltip = "Save";
            bookmark.toggle = &saved;
            bookmark.tone = CUI_TONE_WARNING;
            ccui::toolbar_button(ui, CUI_ICON_BOOKMARK, &bookmark);

            ccui::ToolOptions copy{};
            copy.tooltip = "Copy";
            ccui::toolbar_button(ui, CUI_ICON_COPY, &copy);

            ccui::ToolOptions compare{};
            compare.tooltip = "Compare";
            ccui::toolbar_button(ui, CUI_ICON_PANEL_LEFT, &compare);

            ccui::toolbar_separator(ui);

            ccui::ToolOptions scale_tool{};
            scale_tool.tooltip = "Scale";
            ccui::toolbar_cycle(ui, "scale", scales, 3, scale, &scale_tool);

            ccui::ToolOptions type_tool{};
            type_tool.tooltip = "Format";
            ccui::toolbar_cycle(ui, "type", types, 3, type, &type_tool);

            ccui::toolbar_separator(ui);

            ccui::ToolOptions download{};
            download.tooltip = "Download";
            ccui::toolbar_button(ui, CUI_ICON_DOWNLOAD, &download);
        }

        cui_box files{};
        files.id = "canvas-files";
        files.width = CUI_FILL;
        files.min_width = 280;
        files.max_width = 520;
        files.pad = 4;
        files.gap = 2;
        files.bg = CUI_COLOR_SURFACE;
        files.border = 1;
        files.radius = 14;
        {
            auto files_scope = ccui::column(ui, files);
            for (int k = 0; k < 5; k++) {
                auto id_scope = ccui::id_scope(ui, k);

                cui_box file_row{};
                file_row.dir = CUI_ROW;
                file_row.width = CUI_FILL;
                file_row.height = CUI_PX(44);
                file_row.pad_x = 10;
                file_row.gap = 12;
                file_row.align = CUI_ALIGN_CENTER;
                file_row.radius = 10;
                file_row.bg = picked[k] ? CUI_COLOR_ACCENT_SUBTLE : cui_color{0, 0, 0, 0};
                {
                    auto file_scope = ccui::row(ui, file_row);
                    ccui::checkbox(ui, "##pick", picked[k]);
                    ccui::icon(ui, CUI_ICON_IMAGE, 15, ccui::color_of(ui, CUI_COLOR_TEXT_MUTED));

                    cui_box name_box{};
                    name_box.width = CUI_FILL;
                    {
                        auto name_scope = ccui::box(ui, name_box);
                        ccui::label(ui, names[k]);
                    }

                    ccui::TextOptions size_text{};
                    size_text.size = 12;
                    size_text.color = CUI_COLOR_TEXT_MUTED;
                    size_text.tabular = true;
                    ccui::text(ui, sizes[k], &size_text);
                }
            }
        }

        ccui::SelectionBarOptions bulk{};
        bulk.selected = picked;
        bulk.item_count = 5;
        bulk.anchor = ccui::make_id(ui, "canvas-files");
        ccui::selection_bar(ui, "canvas-bulk", 0, acts, 3, &bulk);
    }
}

/* ---- voice ---------------------------------------------------------------- */

/* A stand-in for a microphone: words with pauses between them. The page measures it
 * 20 times a second, as an app would read its audio input. */
float voice_noise(float t, float s) {
    return (std::sin(t * 1.7f + s) * 0.5f + std::sin(t * 3.1f + s * 2.3f) * 0.3f +
            std::sin(t * 7.3f + s * 0.7f) * 0.2f) *
               0.5f +
           0.5f;
}

float voice_level(float t, float s) {
    return (std::sin(t * 2.6f + s) > -0.45f ? 1.0f : 0.06f) *
           (0.28f + voice_noise(t * 2.4f, s) * 0.72f);
}

constexpr float kVoiceRate = 20.0f; /* levels a second */
constexpr int kVoiceMax = 600;      /* thirty seconds */

struct VoiceMessage {
    float levels[64];
    cui_voice_note note;
    bool mine;
};

/* a spoken conversation that plays in a loop: you ask, it thinks (no sound) and answers */
struct VoiceTurn {
    cui_voice_owner who;
    float seconds;
    bool thinking;
    const char* text;
};
const VoiceTurn kVoiceScript[] = {
    {CUI_VOICE_YOU, 3.2f, false, "What's the weather like tomorrow morning?"},
    {CUI_VOICE_REPLY, 1.4f, true, nullptr},
    {CUI_VOICE_REPLY, 4.2f, false,
     "Clear and cool, about 9 degrees at eight, warming to 15 by noon."},
    {CUI_VOICE_YOU, 2.4f, false, "Should I bring a jacket?"},
    {CUI_VOICE_REPLY, 1.1f, true, nullptr},
    {CUI_VOICE_REPLY, 3.0f, false, "A light one, yes. It's breezy until around ten."},
};

int voice_turn_at(float t, float* into) {
    float total = 0;
    for (const VoiceTurn& turn : kVoiceScript) total += turn.seconds;
    t = std::fmod(t, total);
    for (int k = 0; k < 6; k++) {
        if (t < kVoiceScript[k].seconds) {
            *into = t;
            return k;
        }
        t -= kVoiceScript[k].seconds;
    }
    *into = 0;
    return 0;
}

void page_voice(ccui::ContextRef ui) {
    static char draft[256] = "";
    static bool recording = false;
    static bool muted = false;
    static float take[kVoiceMax];
    static int take_n = 0;
    static VoiceMessage msgs[8];
    static int msg_n = 0;
    static float call[240];
    static std::uint8_t call_who[240];
    static int call_n = 0;
    static double last = -1;
    static double call_start = 0;
    static double next_level = 0;

    const double now = ccui::time(ui);
    const float dt = last < 0 ? 0.0f : static_cast<float>(now - last);
    last = now;
    if (msg_n == 0) { /* a message that came in earlier */
        VoiceMessage* m = &msgs[msg_n++];
        for (int k = 0; k < 64; k++)
            m->levels[k] = (0.2f + voice_noise(k * 0.3f, 0.4f) * 0.8f) *
                           (std::sin(k * 0.45f + 0.4f) > -0.7f ? 1.0f : 0.15f);
        m->note = cui_voice_note{m->levels, 64, 0, 9, 1, false};
    }

    /* measure the "microphone" and the call 20 times a second */
    while (next_level <= now) {
        const auto t = static_cast<float>(next_level);
        if (recording && take_n < kVoiceMax) take[take_n++] = 0.85f * voice_level(t * 1.1f, 1.7f);

        float into;
        const int k = voice_turn_at(t - static_cast<float>(call_start), &into);
        const VoiceTurn* turn = &kVoiceScript[k];
        if (call_n == 240) {
            std::memmove(call, call + 1, sizeof call - sizeof call[0]);
            std::memmove(call_who, call_who + 1, sizeof call_who - 1);
            call_n--;
        }
        call_who[call_n] = static_cast<std::uint8_t>(turn->who);
        call[call_n++] =
            turn->thinking ? CUI_VOICE_SILENT
            : turn->who == CUI_VOICE_YOU
                ? (muted ? 0.0f : 0.8f * voice_level(t * 1.3f, 2))
                : voice_level(t * 1.4f, 5);
        next_level += 1.0 / kVoiceRate;
    }
    if (next_level - now > 1) next_level = now; /* after a pause, start from now */

    section(ui, "Voice messages",
            "Press the microphone to record: the strip scrolls with the level. Cancel throws the "
            "take away, send adds it below.");
    cui_box messages{};
    messages.gap = 10;
    messages.width = CUI_FILL;
    messages.max_width = 620;
    {
        auto messages_scope = ccui::column(ui, messages);

        for (int k = 0; k < msg_n; k++) {
            VoiceMessage* m = &msgs[k];
            if (m->note.playing) { /* the "player": the page plays nothing, it only moves the position */
                m->note.position += dt * (m->note.speed > 0 ? m->note.speed : 1);
                if (m->note.position >= m->note.duration) {
                    m->note.position = 0;
                    m->note.playing = false;
                }
                ccui::request_wakeup(ui, 1.0f / 30.0f);
            }
            {
                auto id_scope = ccui::id_scope(ui, k);

                ccui::VoiceNoteOptions note_opts{};
                note_opts.mine = m->mine;
                ccui::voice_note(ui, "note", m->note, &note_opts);
            }
        }

        ccui::ComposerOptions composer{};
        composer.placeholder = "Message";
        composer.mic = true;
        composer.recording = recording;
        composer.levels = take;
        composer.level_count = take_n;
        composer.record_seconds = static_cast<float>(take_n) / kVoiceRate;
        const int event = ccui::chat_composer(ui, "composer", draft, sizeof draft, &composer);

        if (event & CUI_COMPOSER_RECORD) {
            recording = true;
            take_n = 0;
        }
        if (event & CUI_COMPOSER_CANCEL) recording = false;
        if (event & CUI_COMPOSER_VOICE) {
            recording = false;
            if (msg_n == 8) {
                std::memmove(msgs + 1, msgs + 2, sizeof msgs[0] * 6);
                msg_n--;
            }
            VoiceMessage* m = &msgs[msg_n++];
            ccui::voice_resample(take, take_n, m->levels, 64); /* a short waveform kept with the message */
            m->note = cui_voice_note{m->levels, 64, 0,
                                     static_cast<float>(take_n) / kVoiceRate, 1, false};
            m->mine = true;
            for (int k = 0; k < msg_n; k++) msgs[k].note.levels = msgs[k].levels; /* moved by the memmove */
        }
        if (event & CUI_COMPOSER_SEND) draft[0] = 0;
        if (recording) ccui::request_wakeup(ui, 1.0f / kVoiceRate);
    }

    section(ui, "Voice session",
            "Both voices on one timeline, with the live transcript. While it thinks there is no "
            "sound, so the strip stays flat.");
    float into;
    const int turn_index = voice_turn_at(static_cast<float>(now - call_start), &into);
    const VoiceTurn* current = &kVoiceScript[turn_index];
    /* a turn is only listed after a thinking one when the last thing said was before it */
    const VoiceTurn* said = current->thinking ? &kVoiceScript[turn_index - 1] : current;
    const cui_voice_state state = current->thinking ? CUI_VOICE_THINKING
                                  : current->who == CUI_VOICE_REPLY ? CUI_VOICE_SPEAKING
                                  : muted                          ? CUI_VOICE_MUTED
                                                                   : CUI_VOICE_LISTENING;
    const float reveal = current->thinking ? 1.0f : into / current->seconds * 1.15f;
    const int length = static_cast<int>(std::strlen(said->text));
    const int shown = reveal >= 1 ? length : static_cast<int>(length * reveal);
    char spoken[128];
    std::snprintf(spoken, sizeof spoken, "%.*s", shown, said->text);
    cui_card_opts call_card{};
    call_card.pad = 20;
    call_card.width = CUI_FILL;
    call_card.max_width = 620;
    {
        auto card_scope = ccui::card(ui, call_card);

        ccui::VoiceSessionOptions session{};
        session.owners = call_who;
        session.transcript = spoken;
        session.upcoming = said->text + shown;
        session.speaker = said->who;
        session.muted = &muted;
        const int flags = ccui::voice_session(ui, "call", state, call, call_n, &session);
        if (flags & CUI_VOICE_SESSION_END) {
            call_start = now;
            call_n = 0;
            ccui::ToastOptions toast{};
            toast.description = "A new one starts from the top.";
            ccui::toast(ui, "Call ended", &toast);
        }
    }
    ccui::request_wakeup(ui, 1.0f / kVoiceRate);

    section(ui, "Voice waveform",
            "The strip on its own: the newest levels scroll in from the right, a finished clip "
            "fits the width and seeks.");
    static float clip[160];
    static float clip_progress = 0.3f;
    for (int i = 0; i < 160; i++)
        clip[i] = (0.2f + voice_noise(i * 0.22f, 1.3f) * 0.8f) *
                  (std::sin(i * 0.12f + 1) > -0.75f ? 1.0f : 0.1f);

    cui_box strips{};
    strips.gap = 12;
    strips.width = CUI_FILL;
    strips.max_width = 620;
    {
        auto strips_scope = ccui::column(ui, strips);

        ccui::VoiceWaveOptions live{};
        live.owners = call_who;
        ccui::voice_wave(ui, "live", call, call_n, &live);

        ccui::VoiceWaveOptions whole{};
        whole.progress = &clip_progress;
        ccui::voice_wave(ui, "clip", clip, 160, &whole);
    }
}

/* ---- registry ------------------------------------------------------------ */

struct MorePage {
    const char* name;
    const char* icon;
    void (*function)(ccui::ContextRef);
};

const MorePage kMorePages[] = {
    {"Actions", CUI_ICON_COMMAND, page_actions},
    {"Smart inputs", CUI_ICON_SQUARE_PEN, page_inputs},
    {"Pickers", CUI_ICON_CALENDAR, page_pickers},
    {"Capture", CUI_ICON_UPLOAD, page_capture},
    {"Disclosure", CUI_ICON_LAYERS, page_disclosure},
    {"Reader", CUI_ICON_FILE_TEXT, page_reader},
    {"Data grid", CUI_ICON_GRID_3X3, page_grid},
    {"Code", CUI_ICON_CODE, page_code},
    {"Social and media", CUI_ICON_MESSAGE_SQUARE, page_social},
    {"Planning", CUI_ICON_LIST_CHECKS, page_planning},
    {"More charts", CUI_ICON_CHART_PIE, page_viz},
    {"Motion", CUI_ICON_ACTIVITY, page_motion},
    {"AI", CUI_ICON_MESSAGE_SQUARE, page_ai},
    {"Audio", CUI_ICON_AUDIO_LINES, page_audio},
    {"Files", CUI_ICON_FOLDER, page_files},
    {"Developer tools", CUI_ICON_SQUARE_TERMINAL, page_devtools},
    {"More developer tools", CUI_ICON_BUG, page_devtools2},
    {"Instruments", CUI_ICON_CHART_LINE, page_instruments},
    {"Creative controls", CUI_ICON_PALETTE, page_creative},
    {"Canvas and bars", CUI_ICON_LAYERS, page_canvas},
    {"Voice", CUI_ICON_MIC, page_voice},
};

} // namespace

int more_count() { return static_cast<int>(sizeof kMorePages / sizeof kMorePages[0]); }

const char* more_name(int page) {
    return page >= 0 && page < more_count() ? kMorePages[page].name : "";
}

const char* more_icon(int page) {
    return page >= 0 && page < more_count() ? kMorePages[page].icon : nullptr;
}

void more_page(ccui::ContextRef ui, int page) {
    if (page < 0 || page >= more_count()) return;
    /* ids on different pages never meet */
    auto id = ccui::id_scope(ui, kMorePages[page].name);
    kMorePages[page].function(ui);
}

} // namespace gallery
