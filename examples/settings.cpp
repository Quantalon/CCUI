/* Account settings: section navigation, forms, preferences and a danger zone.
 * On a narrow window the sections become tabs and each setting's label sits
 * above its control.
 *
 * The C version of this example is CUI/examples/settings.c. */
#include <ccui/app.hpp>
#include <ccui/ccui.hpp>

#include <cstdio>
#include <cstring>

namespace {

struct Settings {
    int section = 0;
    char first[64] = {};
    char last[64] = {};
    char email[96] = {};
    char username[48] = {};
    char bio[400] = {};
    char website[96] = {};
    int timezone = 0;
    int language = 0;
    bool email_comments = false;
    bool email_mentions = false;
    bool email_digest = false;
    bool push_all = false;
    bool push_mentions = false;
    bool desktop = false;
    int theme = 0;
    int density = 0;
    int accent = 0;
    float font_scale = 1.0f;
    bool reduced_motion = false;
    bool confirm_delete = false;
    char confirm_text[64] = {};
    bool dirty = false;
};

void field_row(ccui::ContextRef ui, const char* title, const char* desc) {
    cui_box opts{};
    opts.width = CUI_FILL;
    opts.min_width = 200;
    opts.max_width = 240;
    opts.gap = 3;
    auto column = ccui::column(ui, opts);
    ccui::label(ui, title);
    if (desc) {
        ccui::TextOptions text{};
        text.size = 12;
        text.color = CUI_COLOR_TEXT_SECONDARY;
        ccui::text(ui, desc, &text);
    }
}

void profile(ccui::ContextRef ui, Settings& s) {
    cui_card_opts card{};
    card.gap = 24;
    auto card_scope = ccui::card(ui, card);

    cui_box top{};
    top.gap = 16;
    {
        auto top_scope = ccui::row(ui, top);

        ccui::AvatarOptions avatar{};
        avatar.size = 64;
        ccui::avatar(ui, "Maya Okafor", &avatar);

        cui_box column{};
        column.gap = 8;
        column.width = CUI_FILL;
        auto column_scope = ccui::column(ui, column);
        ccui::label(ui, "Profile photo");

        cui_box buttons{};
        buttons.gap = 8;
        {
            auto button_scope = ccui::row(ui, buttons);
            ccui::ButtonOptions upload{};
            upload.icon = CUI_ICON_UPLOAD;
            upload.size = CUI_SIZE_SM;
            ccui::button(ui, "Upload", &upload);

            ccui::ButtonOptions remove{};
            remove.variant = CUI_BUTTON_GHOST;
            remove.size = CUI_SIZE_SM;
            ccui::button(ui, "Remove", &remove);
        }
    }

    ccui::separator(ui);

    cui_box grid{};
    grid.dir = CUI_GRID;
    grid.columns = 2;
    grid.min_column_width = 220;
    grid.gap = 16;
    {
        auto grid_scope = ccui::box(ui, grid);

        ccui::InputOptions first{};
        first.label = "First name";
        if (ccui::input(ui, "first", s.first, sizeof s.first, &first) & CUI_CHANGED) s.dirty = true;

        ccui::InputOptions last{};
        last.label = "Last name";
        if (ccui::input(ui, "last", s.last, sizeof s.last, &last) & CUI_CHANGED) s.dirty = true;

        ccui::InputOptions email{};
        email.label = "Email";
        email.icon = CUI_ICON_MAIL;
        email.hint = "Used for sign in and notifications.";
        if (ccui::input(ui, "email", s.email, sizeof s.email, &email) & CUI_CHANGED) s.dirty = true;

        ccui::InputOptions username{};
        username.label = "Username";
        username.icon = CUI_ICON_AT_SIGN;
        username.error = std::strchr(s.username, ' ') ? "Usernames cannot contain spaces." : nullptr;
        if (ccui::input(ui, "user", s.username, sizeof s.username, &username) & CUI_CHANGED)
            s.dirty = true;
    }

    ccui::InputOptions website{};
    website.label = "Website";
    website.icon = CUI_ICON_GLOBE;
    website.placeholder = "https://";
    if (ccui::input(ui, "web", s.website, sizeof s.website, &website) & CUI_CHANGED) s.dirty = true;

    ccui::InputOptions bio{};
    bio.label = "Bio";
    bio.height = 100;
    bio.hint = "A few words about you. Shown on your public profile.";
    if (ccui::textarea(ui, "bio", s.bio, sizeof s.bio, &bio) & CUI_CHANGED) s.dirty = true;

    cui_box selects{};
    selects.dir = CUI_GRID;
    selects.columns = 2;
    selects.min_column_width = 220;
    selects.gap = 16;
    {
        auto selects_scope = ccui::box(ui, selects);
        static const char* zones[] = {"Pacific Time (UTC-8)", "Eastern Time (UTC-5)",
                                      "London (UTC+0)",       "Berlin (UTC+1)",
                                      "Tehran (UTC+3:30)",    "Tokyo (UTC+9)"};
        ccui::SelectOptions timezone{};
        timezone.label = "Time zone";
        timezone.searchable = true;
        if (ccui::select(ui, "tz", zones, 6, s.timezone, &timezone)) s.dirty = true;

        static const char* langs[] = {"English", "Deutsch", "Español",
                                      "Français", "Italiano", "Português"};
        ccui::SelectOptions language{};
        language.label = "Language";
        if (ccui::select(ui, "lang", langs, 6, s.language, &language)) s.dirty = true;
    }
}

void notifications(ccui::ContextRef ui, Settings& s) {
    cui_card_opts card{};
    card.gap = 20;
    auto card_scope = ccui::card(ui, card);

    cui_box email_row{};
    email_row.align = CUI_ALIGN_START;
    email_row.gap = 24;
    email_row.wrap = true;
    email_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, email_row);
        field_row(ui, "Email", "What we send to your inbox.");

        cui_box list{};
        list.gap = 14;
        list.width = CUI_FILL;
        auto list_scope = ccui::column(ui, list);

        ccui::CheckOptions comments{};
        comments.description = "When someone replies to your comment.";
        s.dirty |= ccui::checkbox(ui, "Comments", s.email_comments, &comments);

        ccui::CheckOptions mentions{};
        mentions.description = "When someone mentions you.";
        s.dirty |= ccui::checkbox(ui, "Mentions", s.email_mentions, &mentions);

        ccui::CheckOptions digest{};
        digest.description = "A summary of activity every Monday.";
        s.dirty |= ccui::checkbox(ui, "Weekly digest", s.email_digest, &digest);
    }

    ccui::separator(ui);

    cui_box push_row{};
    push_row.align = CUI_ALIGN_START;
    push_row.gap = 24;
    push_row.wrap = true;
    push_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, push_row);
        field_row(ui, "Push", "Notifications on your devices.");

        cui_box list{};
        list.gap = 14;
        list.width = CUI_FILL;
        auto list_scope = ccui::column(ui, list);

        s.dirty |= ccui::toggle(ui, "Everything", s.push_all);
        s.dirty |= ccui::toggle(ui, "Mentions only", s.push_mentions);

        ccui::CheckOptions desktop{};
        desktop.description = "Show a banner even when the app is in the background.";
        s.dirty |= ccui::toggle(ui, "Desktop notifications", s.desktop, &desktop);
    }
}

void appearance(ccui::ContextRef ui, Settings& s) {
    cui_card_opts card{};
    card.gap = 20;
    auto card_scope = ccui::card(ui, card);

    cui_box theme_row{};
    theme_row.gap = 24;
    theme_row.wrap = true;
    theme_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, theme_row);
        field_row(ui, "Theme", "Choose how the app looks.");

        const char* themes[] = {"Light", "Dark"};
        const char* icons[] = {CUI_ICON_SUN, CUI_ICON_MOON};
        ccui::SegmentedOptions options{};
        options.icons = icons;
        if (ccui::segmented(ui, "theme", themes, 2, s.theme, &options)) {
            ccui::set_theme(ui, static_cast<cui_theme_mode>(s.theme));
        }
    }

    ccui::separator(ui);

    cui_box accent_row{};
    accent_row.gap = 24;
    accent_row.wrap = true;
    accent_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, accent_row);
        field_row(ui, "Accent", "Used for selection and focus.");

        static const char* accents[] = {"Neutral", "Violet", "Blue",   "Green",
                                        "Amber",   "Orange", "Coral",  "Rose"};
        ccui::SelectOptions options{};
        options.width = CUI_PX(200);
        if (ccui::select(ui, "accent", accents, 8, s.accent, &options)) {
            ccui::set_accent(ui, static_cast<cui_accent>(s.accent));
        }
    }

    ccui::separator(ui);

    cui_box density_row{};
    density_row.gap = 24;
    density_row.wrap = true;
    density_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, density_row);
        field_row(ui, "Density", nullptr);

        const char* density[] = {"Comfortable", "Compact"};
        ccui::SegmentedOptions options{};
        options.size = CUI_SIZE_SM;
        ccui::segmented(ui, "density", density, 2, s.density, &options);
    }

    ccui::separator(ui);

    cui_box scale_row{};
    scale_row.gap = 24;
    scale_row.wrap = true;
    scale_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, scale_row);
        field_row(ui, "Text size", "Scales all text in the app.");

        ccui::SliderOptions options{};
        options.step = 0.05f;
        options.show_value = true;
        options.format = "%.2fx";
        if (ccui::slider(ui, "##fontscale", s.font_scale, 0.85f, 1.3f, &options)) {
            ccui::theme(ui)->font_scale = s.font_scale;
        }
    }

    ccui::separator(ui);

    cui_box motion_row{};
    motion_row.gap = 24;
    motion_row.wrap = true;
    motion_row.width = CUI_FILL;
    {
        auto row_scope = ccui::row(ui, motion_row);
        field_row(ui, "Reduce motion", "Keep state changes, drop travel and bounce.");
        if (ccui::toggle(ui, "##motion", s.reduced_motion)) {
            ccui::set_reduced_motion(ui, s.reduced_motion);
        }
    }
}

void account(ccui::ContextRef ui, Settings& s) {
    cui_card_opts sessions{};
    sessions.gap = 16;
    {
        auto card_scope = ccui::card(ui, sessions);
        ccui::label(ui, "Sessions");

        ccui::ListItemOptions item{};
        item.icon = CUI_ICON_MONITOR;
        item.subtitle = "This device";
        item.trailing = "Now";
        ccui::list_item(ui, "MacBook Pro, Berlin", &item);

        item = ccui::ListItemOptions{};
        item.icon = CUI_ICON_MONITOR;
        item.subtitle = "Chrome";
        item.trailing = "2h ago";
        ccui::list_item(ui, "Windows desktop, Tehran", &item);

        item = ccui::ListItemOptions{};
        item.icon = CUI_ICON_MONITOR;
        item.subtitle = "Firefox";
        item.trailing = "Yesterday";
        ccui::list_item(ui, "Linux laptop, Tokyo", &item);
    }

    cui_card_opts danger{};
    danger.gap = 14;
    {
        auto card_scope = ccui::card(ui, danger);

        cui_box row{};
        row.gap = 16;
        row.wrap = true;
        row.width = CUI_FILL;
        {
            auto row_scope = ccui::row(ui, row);

            cui_box text_column{};
            text_column.gap = 4;
            text_column.width = CUI_FILL;
            text_column.min_width = 220;
            {
                auto column_scope = ccui::column(ui, text_column);

                ccui::TextOptions title{};
                title.font = CUI_FONT_MEDIUM;
                title.color = CUI_COLOR_DANGER;
                ccui::text(ui, "Delete account", &title);
                ccui::secondary(
                    ui,
                    "Permanently remove your account and all of its data. This cannot be undone.");
            }

            ccui::ButtonOptions delete_button{};
            delete_button.variant = CUI_BUTTON_DANGER;
            if (ccui::button(ui, "Delete account", &delete_button)) {
                s.confirm_delete = true;
                s.confirm_text[0] = 0;
            }
        }
    }

    cui_dialog_opts dialog{};
    dialog.description =
        "Type DELETE to confirm. Your projects, comments and files will be removed.";
    {
        auto dialog_scope = ccui::dialog(ui, "Delete account", s.confirm_delete, dialog);
        if (dialog_scope) {
            ccui::InputOptions confirm{};
            confirm.placeholder = "DELETE";
            confirm.autofocus = true;
            ccui::input(ui, "confirm", s.confirm_text, sizeof s.confirm_text, &confirm);

            auto footer = ccui::dialog_footer(ui);
            if (ccui::button(ui, "Cancel")) s.confirm_delete = false;

            ccui::ButtonOptions remove{};
            remove.variant = CUI_BUTTON_DANGER;
            remove.disabled = std::strcmp(s.confirm_text, "DELETE") != 0;
            if (ccui::button(ui, "Delete account", &remove)) {
                s.confirm_delete = false;
                ccui::ToastOptions toast{};
                toast.description = "You have 14 days to change your mind.";
                toast.tone = CUI_TONE_DANGER;
                ccui::toast(ui, "Account scheduled for deletion", &toast);
            }
        }
    }
}

void frame(ccui::ContextRef ui, Settings& s) {
    static const char* sections[] = {"Profile", "Notifications", "Appearance", "Account"};
    static const char* icons[] = {CUI_ICON_USER, CUI_ICON_BELL, CUI_ICON_PALETTE, CUI_ICON_SHIELD};
    static const char* descs[] = {"How others see you.", "Choose what you hear about.",
                                  "Make it yours.", "Security and data."};
    const bool narrow = ccui::viewport_size(ui).x < 760;

    cui_scroll_opts page{};
    page.id = "page";
    page.width = CUI_FILL;
    page.fade_edges = true;
    {
        auto page_scope = ccui::scroll(ui, page);

        cui_box centered{};
        centered.justify = CUI_JUSTIFY_CENTER;
        centered.align = CUI_ALIGN_START;
        {
            auto centered_scope = ccui::row(ui, centered);

            cui_box column{};
            column.width = CUI_FILL;
            column.max_width = 1040.0f;
            column.pad_x = narrow ? 16.0f : 40.0f;
            column.pad_top = narrow ? 20.0f : 40.0f;
            column.pad_bottom = 80.0f;
            column.gap = narrow ? 20.0f : 28.0f;
            {
                auto column_scope = ccui::column(ui, column);

                cui_box header{};
                header.gap = 6;
                {
                    auto header_scope = ccui::column(ui, header);
                    const char* crumbs[] = {"Workspace", "Settings", sections[s.section]};
                    ccui::breadcrumb(ui, crumbs, 3);
                    ccui::heading(ui, "Settings", 1);
                }

                if (narrow) {
                    ccui::TabsOptions tabs{};
                    tabs.variant = CUI_TABS_PILL;
                    tabs.icons = icons;
                    ccui::tabs(ui, "sections", sections, 4, s.section, &tabs);
                }

                cui_box body{};
                body.gap = 40;
                body.align = CUI_ALIGN_START;
                {
                    auto body_scope = ccui::row(ui, body);

                    if (!narrow) {
                        cui_box nav{};
                        nav.width = CUI_PX(220);
                        nav.gap = 2;
                        auto nav_scope = ccui::column(ui, nav);
                        for (int i = 0; i < 4; ++i) {
                            ccui::NavOptions item{};
                            item.icon = icons[i];
                            item.selected = s.section == i;
                            item.group = "sections";
                            if (ccui::nav_item(ui, sections[i], &item)) s.section = i;
                        }
                    }

                    cui_box content{};
                    content.width = CUI_FILL;
                    content.gap = 20;
                    {
                        auto content_scope = ccui::column(ui, content);

                        cui_box heading_box{};
                        heading_box.gap = 4;
                        {
                            auto heading_scope = ccui::column(ui, heading_box);
                            ccui::heading(ui, sections[s.section], 3);
                            ccui::secondary(ui, descs[s.section]);
                        }

                        switch (s.section) {
                            case 0: profile(ui, s); break;
                            case 1: notifications(ui, s); break;
                            case 2: appearance(ui, s); break;
                            default: account(ui, s); break;
                        }

                        cui_box actions{};
                        actions.gap = 8;
                        actions.justify = CUI_JUSTIFY_END;
                        {
                            auto actions_scope = ccui::row(ui, actions);

                            ccui::ButtonOptions discard{};
                            discard.variant = CUI_BUTTON_GHOST;
                            discard.disabled = !s.dirty;
                            if (ccui::button(ui, "Discard", &discard)) s.dirty = false;

                            ccui::ButtonOptions save{};
                            save.variant = CUI_BUTTON_PRIMARY;
                            save.disabled = !s.dirty;
                            save.icon = CUI_ICON_CHECK;
                            if (ccui::button(ui, "Save changes", &save)) {
                                s.dirty = false;
                                ccui::ToastOptions toast{};
                                toast.tone = CUI_TONE_SUCCESS;
                                ccui::toast(ui, "Settings saved", &toast);
                            }
                        }
                    }
                }
            }
        }
    }
}

}  // namespace

int main() {
    Settings state;
    std::snprintf(state.first, sizeof state.first, "Maya");
    std::snprintf(state.last, sizeof state.last, "Okafor");
    std::snprintf(state.email, sizeof state.email, "maya@fieldwork.studio");
    std::snprintf(state.username, sizeof state.username, "maya.okafor");
    std::snprintf(state.website, sizeof state.website, "https://fieldwork.studio");
    std::snprintf(state.bio, sizeof state.bio,
                  "Product designer in Berlin. Currently on onboarding and the settings pages.");
    state.timezone = 3;
    state.email_comments = state.email_mentions = true;
    state.push_mentions = true;
    state.font_scale = 1.0f;

    cui_app_desc desc{};
    desc.title = "Settings";
    desc.width = 1180;
    desc.height = 860;

    return ccui::run(desc, [&](ccui::ContextRef ui) { frame(ui, state); });
}
