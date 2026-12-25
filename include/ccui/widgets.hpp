/*
 * CCUI widgets: thin C++ wrappers for the components most apps use.
 *
 * Everything here forwards to the C API in <cui/cui.h>. Components that are
 * not wrapped remain available as cui_*_ex(ui.get(), ...); see docs/ccui.md
 * for the list.
 */
#ifndef CCUI_WIDGETS_H
#define CCUI_WIDGETS_H

#include "core.hpp"

#include <cstdio>
#include <initializer_list>

namespace ccui {

/* Option structs keep the C layout and field names. With C++20 they can still
 * be written with designated initializers. */
using CardOptions = cui_card_opts;
using ScrollOptions = cui_scroll_opts;
using SplitOptions = cui_split_opts;

using TextOptions = cui_text_opts;
using ButtonOptions = cui_button_opts;
using SegmentedOptions = cui_segmented_opts;
using CheckOptions = cui_check_opts;
using SliderOptions = cui_slider_opts;
using ChipOptions = cui_chip_opts;
using InputOptions = cui_input_opts;
using NumberOptions = cui_number_opts;
using SelectOptions = cui_select_opts;
using DateOptions = cui_date_opts;
using TabsOptions = cui_tabs_opts;
using NavOptions = cui_nav_opts;

using MenuOptions = cui_menu_opts;
using MenuItemOptions = cui_menu_item_opts;
using PopoverOptions = cui_popover_opts;
using DialogOptions = cui_dialog_opts;
using SheetOptions = cui_sheet_opts;
using TreeOptions = cui_tree_opts;
using UserMenuOptions = cui_user_menu_opts;
using VeilOptions = cui_veil_opts;

using ToastOptions = cui_toast_opts;
using AlertOptions = cui_alert_opts;
using ProgressOptions = cui_progress_opts;
using SpinnerOptions = cui_spinner_opts;
using SpinnerStyle = cui_spinner_style;
using SkeletonGroupOptions = cui_skeleton_group_opts;
using StatusSpinnerOptions = cui_status_spinner_opts;
using BadgeOptions = cui_badge_opts;
using AvatarOptions = cui_avatar_opts;
using ListItemOptions = cui_list_item_opts;
using EmptyOptions = cui_empty_opts;
using TimelineOptions = cui_timeline_opts;

using TableColumn = cui_table_column;
using TableOptions = cui_table_opts;
using TableGroupRowOptions = cui_table_group_row_opts;
using TitleBarOptions = cui_title_bar_opts;
using ImageOptions = cui_image_opts;

using Command = cui_command;

/* AI and conversation components. */
using ChatOptions = cui_chat_opts;
using ComposerOptions = cui_composer_opts;
using ToolCallOptions = cui_tool_call_opts;
using AgentPlanOptions = cui_agent_plan_opts;
using AgentStatusOptions = cui_agent_status_opts;
using ContextMeterOptions = cui_context_opts;
using ResponseActionsOptions = cui_response_actions_opts;
using PromptSuggestionsOptions = cui_prompt_suggestions_opts;
using ModelPickerOptions = cui_model_picker_opts;
using ReasoningOptions = cui_reasoning_opts;
using TextFxOptions = cui_text_fx_opts;
using VizItem = cui_viz_item;
using Model = cui_model;
using Source = cui_source;
using PlanStep = cui_plan_step;
using PromptSuggestion = cui_prompt_suggestion;
using TaskStatus = cui_task_status;

namespace detail {

/* snprintf into owned storage: the printf-style wrappers need a terminator
 * that outlives the call, exactly like zstring's view case. */
template <class... Args>
inline std::string format(const char* fmt, Args... args) {
    const int size = std::snprintf(nullptr, 0, fmt, args...);
    if (size <= 0) return {};
    std::string out(static_cast<std::size_t>(size), '\0');
    std::snprintf(out.data(), out.size() + 1, fmt, args...);
    return out;
}

} // namespace detail

/* ------------------------------------------------------------------------- */
/* Text                                                                      */
/* ------------------------------------------------------------------------- */

inline void text(ContextRef ui, zstring value, const TextOptions* opts = nullptr) {
    cui_text_ex(ui.get(), value.c_str(), opts);
}

/* printf-style text. The formatted string is copied during the call, so it may
 * be a temporary. */
template <class... Args>
inline void textf(ContextRef ui, const char* fmt, Args... args) {
    const std::string formatted = detail::format(fmt, args...);
    cui_text_ex(ui.get(), formatted.c_str(), nullptr);
}

inline void heading(ContextRef ui, zstring value, int level) {
    cui_heading(ui.get(), value.c_str(), level);
}

inline void label(ContextRef ui, zstring value) {
    cui_label(ui.get(), value.c_str());
}

inline void secondary(ContextRef ui, zstring value) {
    cui_secondary(ui.get(), value.c_str());
}

inline void muted(ContextRef ui, zstring value) {
    cui_muted(ui.get(), value.c_str());
}

inline void code(ContextRef ui, zstring value) {
    cui_code(ui.get(), value.c_str());
}

inline void kbd(ContextRef ui, zstring value) {
    cui_kbd(ui.get(), value.c_str());
}

inline bool link(ContextRef ui, zstring value) {
    return cui_link(ui.get(), value.c_str());
}

inline void icon(ContextRef ui, zstring name, float size, cui_color color) {
    cui_icon(ui.get(), name.c_str(), size, color);
}

/* ------------------------------------------------------------------------- */
/* Buttons                                                                   */
/* ------------------------------------------------------------------------- */

inline bool button(ContextRef ui, zstring label_text, const ButtonOptions* opts = nullptr) {
    return cui_button_ex(ui.get(), label_text.c_str(), opts);
}

inline bool icon_button(ContextRef ui, zstring icon_name, const ButtonOptions* opts = nullptr) {
    return cui_icon_button_ex(ui.get(), icon_name.c_str(), opts);
}

inline bool segmented(ContextRef ui, zstring id, const char* const* items, int count,
                      int& index, const SegmentedOptions* opts = nullptr) {
    return cui_segmented_ex(ui.get(), id.c_str(), items, count, &index, opts);
}

inline bool segmented(ContextRef ui, zstring id, std::initializer_list<const char*> items,
                      int& index, const SegmentedOptions* opts = nullptr) {
    return cui_segmented_ex(ui.get(), id.c_str(), items.begin(),
                            static_cast<int>(items.size()), &index, opts);
}

/* ------------------------------------------------------------------------- */
/* Selection                                                                 */
/* ------------------------------------------------------------------------- */

inline bool checkbox(ContextRef ui, zstring label_text, bool& value,
                     const CheckOptions* opts = nullptr) {
    return cui_checkbox_ex(ui.get(), label_text.c_str(), &value, opts);
}

/* "switch" is a C++ keyword; CUI's switch is exposed as toggle. */
inline bool toggle(ContextRef ui, zstring label_text, bool& value,
                   const CheckOptions* opts = nullptr) {
    return cui_switch_ex(ui.get(), label_text.c_str(), &value, opts);
}

inline bool radio(ContextRef ui, zstring label_text, int& value, int option,
                  const CheckOptions* opts = nullptr) {
    return cui_radio_ex(ui.get(), label_text.c_str(), &value, option, opts);
}

inline bool radio_group(ContextRef ui, zstring id, const char* const* items, int count, int& index) {
    return cui_radio_group(ui.get(), id.c_str(), items, count, &index);
}

inline bool radio_group(ContextRef ui, zstring id, std::initializer_list<const char*> items,
                        int& index) {
    return cui_radio_group(ui.get(), id.c_str(), items.begin(),
                           static_cast<int>(items.size()), &index);
}

inline bool slider(ContextRef ui, zstring label_text, float& value, float min, float max,
                   const SliderOptions* opts = nullptr) {
    return cui_slider_ex(ui.get(), label_text.c_str(), &value, min, max, opts);
}

inline bool range_slider(ContextRef ui, zstring label_text, float& lo, float& hi,
                         float min, float max) {
    return cui_range_slider(ui.get(), label_text.c_str(), &lo, &hi, min, max);
}

inline bool rating(ContextRef ui, zstring id, int& value, int max) {
    return cui_rating(ui.get(), id.c_str(), &value, max);
}

inline bool chip(ContextRef ui, zstring label_text, bool& selected,
                 const ChipOptions* opts = nullptr) {
    return cui_chip_ex(ui.get(), label_text.c_str(), &selected, opts);
}

/* ------------------------------------------------------------------------- */
/* Text input                                                                */
/* ------------------------------------------------------------------------- */

inline int input(ContextRef ui, zstring id, char* buf, std::size_t cap,
                 const InputOptions* opts = nullptr) {
    return cui_input_ex(ui.get(), id.c_str(), buf, cap, opts);
}

template <std::size_t N>
inline int input(ContextRef ui, zstring id, char (&buf)[N], const InputOptions* opts = nullptr) {
    return cui_input_ex(ui.get(), id.c_str(), buf, N, opts);
}

inline int textarea(ContextRef ui, zstring id, char* buf, std::size_t cap,
                    const InputOptions* opts = nullptr) {
    return cui_textarea_ex(ui.get(), id.c_str(), buf, cap, opts);
}

template <std::size_t N>
inline int textarea(ContextRef ui, zstring id, char (&buf)[N], const InputOptions* opts = nullptr) {
    return cui_textarea_ex(ui.get(), id.c_str(), buf, N, opts);
}

inline int search(ContextRef ui, zstring id, char* buf, std::size_t cap,
                  const InputOptions* opts = nullptr) {
    return cui_search_ex(ui.get(), id.c_str(), buf, cap, opts);
}

template <std::size_t N>
inline int search(ContextRef ui, zstring id, char (&buf)[N], const InputOptions* opts = nullptr) {
    return cui_search_ex(ui.get(), id.c_str(), buf, N, opts);
}

inline bool number(ContextRef ui, zstring id, double& value, double min, double max,
                   const NumberOptions* opts = nullptr) {
    return cui_number_ex(ui.get(), id.c_str(), &value, min, max, opts);
}

/* ------------------------------------------------------------------------- */
/* Select and pickers                                                        */
/* ------------------------------------------------------------------------- */

inline bool select(ContextRef ui, zstring id, const char* const* items, int count,
                   int& index, const SelectOptions* opts = nullptr) {
    return cui_select_ex(ui.get(), id.c_str(), items, count, &index, opts);
}

inline bool select(ContextRef ui, zstring id, std::initializer_list<const char*> items,
                   int& index, const SelectOptions* opts = nullptr) {
    return cui_select_ex(ui.get(), id.c_str(), items.begin(),
                         static_cast<int>(items.size()), &index, opts);
}

inline bool date_picker(ContextRef ui, zstring id, cui_date& value,
                        const DateOptions* opts = nullptr) {
    return cui_date_picker_ex(ui.get(), id.c_str(), &value, opts);
}

inline bool color_picker(ContextRef ui, zstring id, cui_color& value) {
    return cui_color_picker(ui.get(), id.c_str(), &value);
}

/* ------------------------------------------------------------------------- */
/* Navigation                                                                */
/* ------------------------------------------------------------------------- */

inline bool tabs(ContextRef ui, zstring id, const char* const* items, int count,
                 int& index, const TabsOptions* opts = nullptr) {
    return cui_tabs_ex(ui.get(), id.c_str(), items, count, &index, opts);
}

inline bool tabs(ContextRef ui, zstring id, std::initializer_list<const char*> items,
                 int& index, const TabsOptions* opts = nullptr) {
    return cui_tabs_ex(ui.get(), id.c_str(), items.begin(),
                       static_cast<int>(items.size()), &index, opts);
}

inline bool nav_item(ContextRef ui, zstring label_text, const NavOptions* opts = nullptr) {
    return cui_nav_item_ex(ui.get(), label_text.c_str(), opts);
}

inline void nav_section(ContextRef ui, zstring title) {
    cui_nav_section(ui.get(), title.c_str());
}

inline int breadcrumb(ContextRef ui, const char* const* items, int count) {
    return cui_breadcrumb(ui.get(), items, count);
}

inline int breadcrumb(ContextRef ui, std::initializer_list<const char*> items) {
    return cui_breadcrumb(ui.get(), items.begin(), static_cast<int>(items.size()));
}

inline bool pagination(ContextRef ui, zstring id, int& page, int page_count) {
    return cui_pagination(ui.get(), id.c_str(), &page, page_count);
}

inline void stepper(ContextRef ui, const char* const* steps, int count, int current) {
    cui_stepper(ui.get(), steps, count, current);
}

/* ------------------------------------------------------------------------- */
/* Overlays                                                                  */
/* ------------------------------------------------------------------------- */

inline Scope dialog(ContextRef ui, zstring title, bool& open, const DialogOptions& opts = {}) {
    return scope_if(cui_dialog_begin(ui.get(), title.c_str(), &open, &opts),
                    ui.get(), &cui_dialog_end);
}

inline Scope sheet(ContextRef ui, zstring title, bool& open, const SheetOptions& opts = {}) {
    return scope_if(cui_sheet_begin(ui.get(), title.c_str(), &open, &opts),
                    ui.get(), &cui_sheet_end);
}

inline Scope menu(ContextRef ui, zstring label_text, const MenuOptions& opts = {}) {
    return scope_if(cui_menu_begin(ui.get(), label_text.c_str(), &opts),
                    ui.get(), &cui_menu_end);
}

inline Scope context_menu(ContextRef ui, zstring id) {
    return scope_if(cui_context_menu_begin(ui.get(), id.c_str()),
                    ui.get(), &cui_context_menu_end);
}

inline Scope popover(ContextRef ui, zstring id, const PopoverOptions& opts = {}) {
    return scope_if(cui_popover_begin(ui.get(), id.c_str(), &opts),
                    ui.get(), &cui_popover_end);
}

/* Opens, closes or flips a popover from code, for a button elsewhere. */
inline void popover_open(ContextRef ui, zstring id) { cui_popover_open(ui.get(), id.c_str()); }
inline void popover_close(ContextRef ui, zstring id) { cui_popover_close(ui.get(), id.c_str()); }
inline void popover_toggle(ContextRef ui, zstring id) { cui_popover_toggle(ui.get(), id.c_str()); }
inline bool popover_is_open(ContextRef ui, zstring id) {
    return cui_popover_is_open(ui.get(), id.c_str());
}

inline Scope accordion(ContextRef ui, zstring title, bool& open) {
    return scope_if(cui_accordion_begin(ui.get(), title.c_str(), &open),
                    ui.get(), &cui_accordion_end);
}

inline Scope tree(ContextRef ui, zstring label_text, bool& open, const TreeOptions& opts = {}) {
    return scope_if(cui_tree_begin(ui.get(), label_text.c_str(), &open, &opts),
                    ui.get(), &cui_tree_end);
}

/* A leaf or a node whose open state the app does not keep: pass the options
 * with leaf = true and no bool. */
inline Scope tree(ContextRef ui, zstring label_text, const TreeOptions& opts) {
    return scope_if(cui_tree_begin(ui.get(), label_text.c_str(), nullptr, &opts),
                    ui.get(), &cui_tree_end);
}

inline bool tree_clicked(ContextRef ui) { return cui_tree_clicked(ui.get()); }

/* The top row of a window that draws its own title bar: an optional icon and
 * title, the app's controls, then the window buttons. Without a custom title
 * bar it is the same bar without window buttons. A sidebar can add a segment
 * with TitleBarOptions::no_window_buttons. */
inline Scope title_bar(ContextRef ui, zstring id, const TitleBarOptions* opts = nullptr) {
    cui_title_bar_begin(ui.get(), id.c_str(), opts);
    return Scope(ui.get(), &cui_title_bar_end);
}

/* Covers what is built inside with a moving dither (a picture, a secret, a
 * spoiler) until *revealed; a click, Enter or Space dissolves it. Pass `changed`
 * to learn whether a click or a key flipped the flag this frame. */
inline Scope veil(ContextRef ui, zstring id, bool& revealed, const VeilOptions& opts = {},
                  bool* changed = nullptr) {
    const bool flipped = cui_veil_begin_ex(ui.get(), id.c_str(), &revealed, &opts);
    if (changed) *changed = flipped;
    return Scope(ui.get(), &cui_veil_end);
}

/* The row of buttons at the bottom of a dialog. */
inline Scope dialog_footer(ContextRef ui) {
    cui_dialog_footer_begin(ui.get());
    return Scope(ui.get(), &cui_dialog_footer_end);
}

/* A button that opens an account menu: name, detail and status above items. */
inline Scope user_menu(ContextRef ui, zstring name, const UserMenuOptions& opts = {}) {
    return scope_if(cui_user_menu_begin(ui.get(), name.c_str(), &opts),
                    ui.get(), &cui_user_menu_end);
}

inline bool menu_item(ContextRef ui, zstring label_text, const MenuItemOptions* opts = nullptr) {
    return cui_menu_item_ex(ui.get(), label_text.c_str(), opts);
}

inline void menu_separator(ContextRef ui) { cui_menu_separator(ui.get()); }
inline void menu_label(ContextRef ui, zstring value) { cui_menu_label(ui.get(), value.c_str()); }
inline void tooltip(ContextRef ui, zstring value) { cui_tooltip(ui.get(), value.c_str()); }

/* ------------------------------------------------------------------------- */
/* Feedback                                                                  */
/* ------------------------------------------------------------------------- */

inline int toast(ContextRef ui, zstring title, const ToastOptions* opts = nullptr) {
    return cui_toast_ex(ui.get(), title.c_str(), opts);
}

inline bool toast_action_clicked(ContextRef ui, int handle) {
    return cui_toast_action_clicked(ui.get(), handle);
}

inline void toast_dismiss(ContextRef ui, int handle) {
    cui_toast_dismiss(ui.get(), handle);
}

inline bool alert(ContextRef ui, zstring title, const AlertOptions* opts = nullptr) {
    return cui_alert_ex(ui.get(), title.c_str(), opts);
}

inline void progress(ContextRef ui, float value, const ProgressOptions* opts = nullptr) {
    cui_progress_ex(ui.get(), value, opts);
}

/* A spinner for as long as you call it: the plain ring, or one of the dither
 * styles in SpinnerOptions::style. */
inline void spinner(ContextRef ui, float size, const SpinnerOptions* opts = nullptr) {
    cui_spinner_ex(ui.get(), size, opts);
}

inline void skeleton(ContextRef ui, cui_size width, float height) {
    cui_skeleton(ui.get(), width, height);
}

/* Placeholders built inside share one shine, and in dots with dither = true. */
inline Scope skeleton_group(ContextRef ui, const SkeletonGroupOptions& opts = {}) {
    cui_skeleton_group_begin_ex(ui.get(), &opts);
    return Scope(ui.get(), &cui_skeleton_group_end);
}

/* A ring while a status is busy that resolves into a check or a cross. Returns
 * true while it still shows something. */
inline bool status_spinner(ContextRef ui, zstring id, cui_status status,
                           const StatusSpinnerOptions* opts = nullptr) {
    return cui_status_spinner_ex(ui.get(), id.c_str(), status, opts);
}

inline void badge(ContextRef ui, zstring value, const BadgeOptions* opts = nullptr) {
    cui_badge_ex(ui.get(), value.c_str(), opts);
}

inline void avatar(ContextRef ui, zstring name, const AvatarOptions* opts = nullptr) {
    cui_avatar_ex(ui.get(), name.c_str(), opts);
}

inline void avatar_group(ContextRef ui, const char* const* names, int count, int max_visible,
                         float size) {
    cui_avatar_group(ui.get(), names, count, max_visible, size);
}

inline void avatar_group(ContextRef ui, std::initializer_list<const char*> names, int max_visible,
                         float size) {
    cui_avatar_group(ui.get(), names.begin(), static_cast<int>(names.size()), max_visible, size);
}

inline bool empty_state(ContextRef ui, zstring title, const EmptyOptions* opts = nullptr) {
    return cui_empty_state_ex(ui.get(), title.c_str(), opts);
}

/* A figure whose changed digits roll into place: pass the formatted text. */
inline void number_roll(ContextRef ui, zstring id, zstring value,
                        const TextFxOptions* opts = nullptr) {
    cui_number_roll_ex(ui.get(), id.c_str(), value.c_str(), opts);
}

inline void progress_ring(ContextRef ui, zstring label, float value, float size) {
    cui_progress_ring(ui.get(), label.c_str(), value, size);
}

inline bool copy_button(ContextRef ui, zstring id, zstring value) {
    return cui_copy_button(ui.get(), id.c_str(), value.c_str());
}

/* ------------------------------------------------------------------------- */
/* Command palette                                                           */
/* ------------------------------------------------------------------------- */

inline int command_palette(ContextRef ui, bool& open, const Command* commands, int count) {
    return cui_command_palette(ui.get(), &open, commands, count);
}

inline int command_palette(ContextRef ui, bool& open, std::initializer_list<Command> commands) {
    return cui_command_palette(ui.get(), &open, commands.begin(),
                               static_cast<int>(commands.size()));
}

/* The text typed into the palette's search field, or "" while it is closed.
 * Call in the palette's id scope; before that call it is the last frame's text. */
inline const char* command_palette_query(ContextRef ui) noexcept {
    return cui_command_palette_query(ui.get());
}

/* ------------------------------------------------------------------------- */
/* Activity                                                                  */
/* ------------------------------------------------------------------------- */

inline void timeline_item(ContextRef ui, zstring title, const TimelineOptions* opts = nullptr) {
    cui_timeline_item_ex(ui.get(), title.c_str(), opts);
}

/* ------------------------------------------------------------------------- */
/* Data                                                                      */
/* ------------------------------------------------------------------------- */

inline bool list_item(ContextRef ui, zstring title, const ListItemOptions* opts = nullptr) {
    return cui_list_item_ex(ui.get(), title.c_str(), opts);
}

/* The columns array is read again by table_row/table_cell until table_end, so
 * it must outlive the block. Do not pass a temporary initializer_list. */
inline Scope table(ContextRef ui, zstring id, const TableColumn* columns, int count,
                   const TableOptions* opts = nullptr) {
    return scope_if(cui_table_begin_ex(ui.get(), id.c_str(), columns, count, opts),
                    ui.get(), &cui_table_end);
}

inline bool table_row(ContextRef ui, bool selected = false) {
    return cui_table_row(ui.get(), selected);
}

/* Inside a table: scrolls the rows so `row` (counting only table_row calls) is
 * in view with the least movement. */
inline void table_reveal_row(ContextRef ui, int row) { cui_table_reveal_row(ui.get(), row); }

/* Inside a table: a group header row whose cells follow as after table_row.
 * Returns true on the frame *open changes; its cells hold the group's name and
 * totals. */
inline bool table_group_row(ContextRef ui, bool& open,
                            const TableGroupRowOptions* opts = nullptr) {
    return cui_table_group_row_ex(ui.get(), &open, opts);
}

inline void table_cell(ContextRef ui) { cui_table_cell(ui.get()); }

inline void table_cell_text(ContextRef ui, zstring value) {
    cui_table_cell_text(ui.get(), value.c_str());
}

template <class... Args>
inline void table_cell_textf(ContextRef ui, const char* fmt, Args... args) {
    const std::string formatted = detail::format(fmt, args...);
    cui_table_cell_text(ui.get(), formatted.c_str());
}

/* ------------------------------------------------------------------------- */
/* AI and conversation                                                       */
/* ------------------------------------------------------------------------- */

inline void chat_message(ContextRef ui, zstring message, const ChatOptions* opts = nullptr) {
    cui_chat_message_ex(ui.get(), message.c_str(), opts);
}

inline void chat_divider(ContextRef ui, zstring label) {
    cui_chat_divider(ui.get(), label.c_str());
}

inline void typing_indicator(ContextRef ui, zstring name) {
    cui_typing_indicator(ui.get(), name.c_str());
}

inline int chat_composer(ContextRef ui, zstring id, char* buf, std::size_t cap,
                         const ComposerOptions* opts = nullptr) {
    return cui_chat_composer_ex(ui.get(), id.c_str(), buf, cap, opts);
}

template <std::size_t N>
inline int chat_composer(ContextRef ui, zstring id, char (&buf)[N],
                         const ComposerOptions* opts = nullptr) {
    return cui_chat_composer_ex(ui.get(), id.c_str(), buf, N, opts);
}

inline int source_list(ContextRef ui, zstring id, const Source* sources, int count) {
    return cui_source_list(ui.get(), id.c_str(), sources, count);
}

inline bool citation(ContextRef ui, int number, const Source& source) {
    return cui_citation(ui.get(), number, &source);
}

inline void context_meter(ContextRef ui, zstring id, float used, float limit,
                          const ContextMeterOptions* opts = nullptr) {
    cui_context_meter_ex(ui.get(), id.c_str(), used, limit, opts);
}

inline int agent_plan(ContextRef ui, zstring id, const PlanStep* steps, int count,
                      const AgentPlanOptions* opts = nullptr) {
    return cui_agent_plan_ex(ui.get(), id.c_str(), steps, count, opts);
}

inline void agent_status(ContextRef ui, zstring value, const AgentStatusOptions* opts = nullptr) {
    cui_agent_status_ex(ui.get(), value.c_str(), opts);
}

inline bool model_picker(ContextRef ui, zstring id, const Model* models, int count, int& selected,
                         const ModelPickerOptions* opts = nullptr) {
    return cui_model_picker_ex(ui.get(), id.c_str(), models, count, &selected, opts);
}

inline int prompt_suggestions(ContextRef ui, zstring id, const PromptSuggestion* items, int count,
                              const PromptSuggestionsOptions* opts = nullptr) {
    return cui_prompt_suggestions_ex(ui.get(), id.c_str(), items, count, opts);
}

inline int response_actions(ContextRef ui, zstring id,
                            const ResponseActionsOptions* opts = nullptr) {
    return cui_response_actions_ex(ui.get(), id.c_str(), opts);
}

/* A model's thinking: the body folds away once it has finished. */
inline Scope reasoning(ContextRef ui, zstring id, const ReasoningOptions& opts = {}) {
    return scope_if(cui_reasoning_begin(ui.get(), id.c_str(), &opts),
                    ui.get(), &cui_reasoning_end);
}

inline void tool_call(ContextRef ui, zstring id, zstring name,
                      const ToolCallOptions* opts = nullptr) {
    cui_tool_call_ex(ui.get(), id.c_str(), name.c_str(), opts);
}

/* Types text out; true once it is complete. */
inline bool typewriter(ContextRef ui, zstring id, zstring text,
                       const TextFxOptions* opts = nullptr) {
    return cui_typewriter_ex(ui.get(), id.c_str(), text.c_str(), opts);
}

/* ------------------------------------------------------------------------- */
/* Images                                                                    */
/* ------------------------------------------------------------------------- */

inline void image(ContextRef ui, cui_texture texture, const ImageOptions* opts = nullptr) {
    cui_image_ex(ui.get(), texture, opts);
}

} // namespace ccui

#endif /* CCUI_WIDGETS_H */
