/*
 * CCUI components: the rest of CUI's component set, wrapped.
 *
 * <ccui/ccui.hpp> (core + widgets) covers the components most apps use.
 * This header wraps the larger and more specialised families: charts,
 * instruments, data grids, planning boards, media, audio, files, developer
 * tools and the small components that go with them. Like the rest of CCUI it
 * is a thin facade: every wrapper is one forward to the C API, and anything
 * not wrapped here is still available as cui_*_ex(ui.get(), ...).
 *
 *   #include <ccui/components.hpp>
 *
 * Option structs keep their C layout and names, so a wrapper is called with
 * the same aggregate its C counterpart takes. Scopes close on destruction;
 * the few components whose end function returns a value have a small guard
 * whose end() returns it.
 *
 * MIT License. See LICENSE.
 */
#ifndef CCUI_COMPONENTS_H
#define CCUI_COMPONENTS_H

#include "widgets.hpp"

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

namespace ccui {

/* ------------------------------------------------------------------------- */
/* Option and data struct aliases                                            */
/* ------------------------------------------------------------------------- */

using BannerOptions = cui_banner_opts;
using BarListOptions = cui_bar_list_opts;
using BoardOptions = cui_board_opts;
using BoardItemOptions = cui_board_item_opts;
using BoardLinkOptions = cui_board_link_opts;
using CandlestickOptions = cui_candlestick_opts;
using CanvasControlsOptions = cui_canvas_controls_opts;
using CanvasOptions = cui_canvas_opts;
using CardStackOptions = cui_card_stack_opts;
using CarouselOptions = cui_carousel_opts;
using ChartOptions = cui_chart_opts;
using CodeOptions = cui_code_opts;
using CommentOptions = cui_comment_opts;
using CompareOptions = cui_compare_opts;
using ConfirmOptions = cui_confirm_opts;
using ConfirmPopoverOptions = cui_confirm_popover_opts;
using CountdownOptions = cui_countdown_opts;
using CounterOptions = cui_counter_opts;
using CoverageOptions = cui_coverage_opts;
using CropperOptions = cui_cropper_opts;
using DateRangeOptions = cui_date_range_opts;
using DockItemOptions = cui_dock_item_opts;
using DockOptions = cui_dock_opts;
using DotChartOptions = cui_dot_chart_opts;
using DotDisplayOptions = cui_dot_display_opts;
using DropzoneOptions = cui_dropzone_opts;
using EmojiPickerOptions = cui_emoji_picker_opts;
using EventTrackOptions = cui_event_track_opts;
using ExpandableCardOptions = cui_expandable_card_opts;
using ExpandableTextOptions = cui_expandable_text_opts;
using FaderOptions = cui_fader_opts;
using FileBrowserOptions = cui_file_browser_opts;
using FilePickerOptions = cui_file_picker_opts;
using FilterField = cui_filter_field;
using FormatBarOptions = cui_format_bar_opts;
using FunnelOptions = cui_funnel_opts;
using GanttOptions = cui_gantt_opts;
using GradientSliderOptions = cui_gradient_slider_opts;
using GradientTextOptions = cui_gradient_text_opts;
using GridColumn = cui_grid_column;
using GridOptions = cui_grid_opts;
using HeatmapOptions = cui_heatmap_opts;
using CalendarHeatmapOptions = cui_calendar_heatmap_opts;
using HistogramOptions = cui_histogram_opts;
using HoldOptions = cui_hold_opts;
using HoverCardOptions = cui_hover_card_opts;
using AspectPickerOptions = cui_aspect_picker_opts;
using ImageViewerOptions = cui_image_viewer_opts;
using InlineEditOptions = cui_inline_edit_opts;
using JsonOptions = cui_json_opts;
using KanbanColumnOptions = cui_kanban_column_opts;
using KnobOptions = cui_knob_opts;
using KvEditorOptions = cui_kv_editor_opts;
using LevelMeterOptions = cui_level_meter_opts;
using LiveCursorsOptions = cui_live_cursors_opts;
using LoaderOptions = cui_loader_opts;
using MetricOptions = cui_metric_opts;
using MoneyOptions = cui_money_opts;
using MonthOptions = cui_month_opts;
using MultiSelectOptions = cui_multi_select_opts;
using NowPlayingOptions = cui_now_playing_opts;
using OptionActionOptions = cui_option_action_opts;
using PaletteStripOptions = cui_palette_strip_opts;
using PatternMeterOptions = cui_pattern_meter_opts;
using PresencePillOptions = cui_presence_pill_opts;
using RadarOptions = cui_radar_opts;
using RadialGaugeOptions = cui_radial_gauge_opts;
using RadioCardsOptions = cui_radio_cards_opts;
using RatioSliderOptions = cui_ratio_slider_opts;
using ReadoutOptions = cui_readout_opts;
using RegexTesterOptions = cui_regex_tester_opts;
using RequestBarOptions = cui_request_bar_opts;
using ResultCardOptions = cui_result_card_opts;
using RingsOptions = cui_rings_opts;
using RulerOptions = cui_ruler_opts;
using SankeyOptions = cui_sankey_opts;
using ScatterOptions = cui_scatter_opts;
using ScheduleOptions = cui_schedule_opts;
using ScrubOptions = cui_scrub_opts;
using SeedFieldOptions = cui_seed_field_opts;
using SelectionBarOptions = cui_selection_bar_opts;
using SelectionRingOptions = cui_selection_ring_opts;
using ShortcutRecorderOptions = cui_shortcut_recorder_opts;
using SignatureOptions = cui_signature_opts;
using SpeedDialOptions = cui_speed_dial_opts;
using SplitBarOptions = cui_split_bar_opts;
using SplitButtonOptions = cui_split_button_opts;
using SpotlightOptions = cui_spotlight_opts;
using StackTraceOptions = cui_stack_trace_opts;
using StatusButtonOptions = cui_status_button_opts;
using StatusTagOptions = cui_status_tag_opts;
using StepSliderOptions = cui_step_slider_opts;
using TabBarOptions = cui_tab_bar_opts;
using TagOptions = cui_tag_opts;
using TestExplorerOptions = cui_test_explorer_opts;
using TileOptions = cui_tile_opts;
using TimeHistogramOptions = cui_time_histogram_opts;
using TimeOptions = cui_time_opts;
using ToggleGroupOptions = cui_toggle_group_opts;
using ToolbarOptions = cui_toolbar_opts;
using ToolbarRadioOptions = cui_toolbar_radio_opts;
using ToolOptions = cui_tool_opts;
using TourOptions = cui_tour_opts;
using TraceOptions = cui_trace_opts;
using TreemapOptions = cui_treemap_opts;
using UptimeOptions = cui_uptime_opts;
using VoiceNoteOptions = cui_voice_note_opts;
using VoiceOrbOptions = cui_voice_orb_opts;
using VoiceSessionOptions = cui_voice_session_opts;
using VoiceWaveOptions = cui_voice_wave_opts;
using WaffleOptions = cui_waffle_opts;
using WaveformOptions = cui_waveform_opts;
using WeekOptions = cui_week_opts;
using WheelOptions = cui_wheel_opts;

using ApiEndpoint = cui_api_endpoint;
using ApiParam = cui_api_param;
using ApiExplorerResult = cui_api_explorer_result;
using Aspect = cui_aspect;
using BoardTarget = cui_board_target;
using BlameCommit = cui_blame_commit;
using BlameResult = cui_blame_result;
using CalEvent = cui_cal_event;
using Candle = cui_candle;
using CanvasResult = cui_canvas_result;
using CanvasToggle = cui_canvas_toggle;
using ChartAnnotation = cui_chart_annotation;
using CheckStep = cui_check_step;
using Choice = cui_choice;
using Commit = cui_commit;
using CommitGraphResult = cui_commit_graph_result;
using CoverageFile = cui_coverage_file;
using CoverageResult = cui_coverage_result;
using DateRange = cui_date_range;
using Diagnostic = cui_diagnostic;
using DotChartResult = cui_dot_chart_result;
using DotSeries = cui_dot_series;
using EventTrackResult = cui_event_track_result;
using FeatureFlag = cui_feature_flag;
using FeatureFlagsResult = cui_feature_flags_result;
using FileBrowserResult = cui_file_browser_result;
using FileEntry = cui_file_entry;
using GanttTask = cui_gantt_task;
using GaugeBand = cui_gauge_band;
using GraphEdge = cui_graph_edge;
using GraphNode = cui_graph_node;
using GraphResult = cui_graph_result;
using HistogramSeries = cui_histogram_series;
using ImageView = cui_image_view;
using KanbanMove = cui_kanban_move;
using KeyCombo = cui_key_combo;
using KeymapBinding = cui_keymap_binding;
using KeymapResult = cui_keymap_result;
using KvPair = cui_kv_pair;
using LiveUser = cui_live_user;
using MeterPart = cui_meter_part;
using MonthEvent = cui_month_event;
using MonthResult = cui_month_result;
using NetRequest = cui_net_request;
using NodeView = cui_node_view;
using NowPlaying = cui_now_playing;
using PipelineJob = cui_pipeline_job;
using PipelineResult = cui_pipeline_result;
using PresenceUser = cui_presence_user;
using ProblemsResult = cui_problems_result;
using QueryField = cui_query_field;
using QueryNode = cui_query_node;
using QueryOptions = cui_query_opts;
using Reaction = cui_reaction;
using RegexTesterResult = cui_regex_tester_result;
using RequestBarResult = cui_request_bar_result;
using SankeyLink = cui_sankey_link;
using ScatterSeries = cui_scatter_series;
using ScheduleResult = cui_schedule_result;
using SelectionAction = cui_selection_action;
using Series = cui_series;
using SpeedAction = cui_speed_action;
using StackFrame = cui_stack_frame;
using StackTraceResult = cui_stack_trace_result;
using SwipeAction = cui_swipe_action;
using TabBarItem = cui_tab_bar_item;
using TerminalBuffer = cui_terminal_buffer;
using TerminalLine = cui_terminal_line;
using TerminalOptions = cui_terminal_opts;
using TerminalResult = cui_terminal_result;
using TestExplorerResult = cui_test_explorer_result;
using TestItem = cui_test_item;
using TextFormat = cui_text_format;
using TextStyle = cui_text_style;
using TickerItem = cui_ticker_item;
using TickerOptions = cui_ticker_opts;
using TocItem = cui_toc_item;
using TourStep = cui_tour_step;
using TraceLink = cui_trace_link;
using TraceMarker = cui_trace_marker;
using TraceResult = cui_trace_result;
using TraceSpan = cui_trace_span;
using TraceTrack = cui_trace_track;
using TraceView = cui_trace_view;
using TreeNode = cui_tree_node;
using TreeTableEvents = cui_tree_table_events;
using TreeTableOptions = cui_tree_table_opts;
using UptimeResult = cui_uptime_result;
using UptimeService = cui_uptime_service;
using VoiceNote = cui_voice_note;
using WaterfallOptions = cui_waterfall_opts;
using WaterfallResult = cui_waterfall_result;
using KeymapOptions = cui_keymap_opts;
using CommitGraphOptions = cui_commit_graph_opts;
using GraphOptions = cui_graph_opts;
using ProblemsOptions = cui_problems_opts;
using PipelineOptions = cui_pipeline_opts;
using FeatureFlagsOptions = cui_feature_flags_opts;
using ApiExplorerOptions = cui_api_explorer_opts;
using TimeHistogramResult = cui_time_histogram_result;
using ChecklistOptions = cui_checklist_opts;
using BlameOptions = cui_blame_opts;

/* Enums, for the parameters that want the type by name. */
using AxisLabel = cui_axis_label_fn;
using BoardCap = cui_board_cap;
using BoardDash = cui_board_dash;
using BoardPath = cui_board_path;
using GanttState = cui_gantt_state;
using GaugeStyle = cui_gauge_style;
using GradientTrack = cui_gradient_track;
using TagStatus = cui_tag_status;
using ToolbarStyle = cui_toolbar_style;
using VoiceOwner = cui_voice_owner;

/* ------------------------------------------------------------------------- */
/* Scopes whose end returns a value                                          */
/* ------------------------------------------------------------------------- */

/* cui_reorder_end reports whether the order changed. */
class [[nodiscard]] ReorderScope {
public:
    ReorderScope() noexcept = default;

    ReorderScope(ContextRef ui, zstring id, int* order, int count) : ui_(ui.get()) {
        if (ui_) cui_reorder_begin(ui_, id.c_str(), order, count);
    }

    ~ReorderScope() { (void)end(); }

    ReorderScope(ReorderScope&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}
    ReorderScope& operator=(ReorderScope&&) = delete;
    ReorderScope(const ReorderScope&) = delete;
    ReorderScope& operator=(const ReorderScope&) = delete;

    /* Closes the block and returns true when the user moved a row. Closing
     * twice is safe and returns false the second time. */
    bool end() noexcept {
        if (!ui_) return false;
        cui_ctx* ui = std::exchange(ui_, nullptr);
        return cui_reorder_end(ui);
    }

private:
    cui_ctx* ui_ = nullptr;
};

/* cui_swipe_item_end returns the chosen action, -1 when none. */
class [[nodiscard]] SwipeScope {
public:
    SwipeScope() noexcept = default;

    SwipeScope(ContextRef ui, zstring id, const SwipeAction* left, int left_count,
               const SwipeAction* right, int right_count)
        : ui_(ui.get()) {
        if (ui_) cui_swipe_item_begin(ui_, id.c_str(), left, left_count, right, right_count);
    }

    ~SwipeScope() { (void)end(); }

    SwipeScope(SwipeScope&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}
    SwipeScope& operator=(SwipeScope&&) = delete;
    SwipeScope(const SwipeScope&) = delete;
    SwipeScope& operator=(const SwipeScope&) = delete;

    int end() noexcept {
        if (!ui_) return -1;
        cui_ctx* ui = std::exchange(ui_, nullptr);
        return cui_swipe_item_end(ui);
    }

private:
    cui_ctx* ui_ = nullptr;
};

/* cui_card_stack_end returns -1, 0 or 1 when the top card leaves. */
class [[nodiscard]] CardStackScope {
public:
    CardStackScope() noexcept = default;

    CardStackScope(ContextRef ui, zstring id, int count, const CardStackOptions* opts = nullptr)
        : ui_(ui.get()) {
        if (ui_) cui_card_stack_begin(ui_, id.c_str(), count, opts);
    }

    ~CardStackScope() { (void)end(); }

    CardStackScope(CardStackScope&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}
    CardStackScope& operator=(CardStackScope&&) = delete;
    CardStackScope(const CardStackScope&) = delete;
    CardStackScope& operator=(const CardStackScope&) = delete;

    int end() noexcept {
        if (!ui_) return 0;
        cui_ctx* ui = std::exchange(ui_, nullptr);
        return cui_card_stack_end(ui);
    }

private:
    cui_ctx* ui_ = nullptr;
};

/* Builds rows only while the grid is open; closes at the end of the block. */
class [[nodiscard]] DataGridScope {
public:
    DataGridScope() noexcept = default;

    DataGridScope(ContextRef ui, zstring id, const GridColumn* columns, int column_count,
                  int row_count, int* first, int* last, const GridOptions* opts = nullptr)
        : ui_(ui.get()) {
        open_ = ui_ != nullptr &&
                cui_data_grid_begin_ex(ui_, id.c_str(), columns, column_count, row_count, first, last,
                                       opts);
    }

    ~DataGridScope() {
        if (open_) cui_data_grid_end(ui_);
    }

    DataGridScope(DataGridScope&& other) noexcept
        : ui_(other.ui_), open_(std::exchange(other.open_, false)) {}
    DataGridScope& operator=(DataGridScope&&) = delete;
    DataGridScope(const DataGridScope&) = delete;
    DataGridScope& operator=(const DataGridScope&) = delete;

    explicit operator bool() const noexcept { return open_; }

private:
    cui_ctx* ui_ = nullptr;
    bool open_ = false;
};

/* The board reports a drop through end(move); both calls are safe. */
class [[nodiscard]] KanbanScope {
public:
    KanbanScope() noexcept = default;

    KanbanScope(ContextRef ui, zstring id) : ui_(ui.get()) {
        if (ui_) cui_kanban_begin(ui_, id.c_str());
    }

    ~KanbanScope() {
        if (ui_) {
            KanbanMove ignored{};
            cui_kanban_end(ui_, &ignored);
        }
    }

    KanbanScope(KanbanScope&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}
    KanbanScope& operator=(KanbanScope&&) = delete;
    KanbanScope(const KanbanScope&) = delete;
    KanbanScope& operator=(const KanbanScope&) = delete;

    bool end(KanbanMove* move) noexcept {
        if (!ui_) return false;
        cui_ctx* ui = std::exchange(ui_, nullptr);
        return cui_kanban_end(ui, move);
    }

private:
    cui_ctx* ui_ = nullptr;
};

/* operator bool is true when the column's add button was clicked. */
class [[nodiscard]] KanbanColumnScope {
public:
    KanbanColumnScope(ContextRef ui, zstring title, int card_count,
                      const KanbanColumnOptions* opts = nullptr)
        : ui_(ui.get()),
          add_clicked_(ui_ != nullptr &&
                       cui_kanban_column_begin_ex(ui_, title.c_str(), card_count, opts)) {}

    ~KanbanColumnScope() {
        if (ui_) cui_kanban_column_end(ui_);
    }

    KanbanColumnScope(KanbanColumnScope&& other) noexcept
        : ui_(std::exchange(other.ui_, nullptr)),
          add_clicked_(std::exchange(other.add_clicked_, false)) {}
    KanbanColumnScope& operator=(KanbanColumnScope&&) = delete;
    KanbanColumnScope(const KanbanColumnScope&) = delete;
    KanbanColumnScope& operator=(const KanbanColumnScope&) = delete;

    explicit operator bool() const noexcept { return add_clicked_; }

private:
    cui_ctx* ui_ = nullptr;
    bool add_clicked_ = false;
};

/* operator bool is true when the card was clicked. */
class [[nodiscard]] KanbanCardScope {
public:
    KanbanCardScope(ContextRef ui, int card_id)
        : ui_(ui.get()), clicked_(ui_ != nullptr && cui_kanban_card_begin(ui_, card_id)) {}

    ~KanbanCardScope() {
        if (ui_) cui_kanban_card_end(ui_);
    }

    KanbanCardScope(KanbanCardScope&& other) noexcept
        : ui_(std::exchange(other.ui_, nullptr)),
          clicked_(std::exchange(other.clicked_, false)) {}
    KanbanCardScope& operator=(KanbanCardScope&&) = delete;
    KanbanCardScope(const KanbanCardScope&) = delete;
    KanbanCardScope& operator=(const KanbanCardScope&) = delete;

    explicit operator bool() const noexcept { return clicked_; }

private:
    cui_ctx* ui_ = nullptr;
    bool clicked_ = false;
};

/* cui_tree_table_end reports what the user did: the activated node, the nodes to
 * load, a selection or sort change, and the nodes of a drag and drop. end()
 * returns it; the destructor closes a block the caller left open. */
class [[nodiscard]] TreeTableScope {
public:
    TreeTableScope() noexcept = default;

    TreeTableScope(ContextRef ui, zstring id, const GridColumn* columns, int column_count,
                   TreeNode* nodes, int node_count, const TreeTableOptions* opts = nullptr)
        : ui_(ui.get()) {
        if (ui_)
            cui_tree_table_begin_ex(ui_, id.c_str(), columns, column_count, nodes, node_count,
                                    opts);
    }

    ~TreeTableScope() { (void)end(); }

    TreeTableScope(TreeTableScope&& other) noexcept : ui_(std::exchange(other.ui_, nullptr)) {}
    TreeTableScope& operator=(TreeTableScope&&) = delete;
    TreeTableScope(const TreeTableScope&) = delete;
    TreeTableScope& operator=(const TreeTableScope&) = delete;

    TreeTableEvents end() noexcept {
        if (!ui_) return TreeTableEvents{};
        cui_ctx* ui = std::exchange(ui_, nullptr);
        return cui_tree_table_end(ui);
    }

private:
    cui_ctx* ui_ = nullptr;
};

/* ------------------------------------------------------------------------- */
/* Layout, identity and small components                                     */
/* ------------------------------------------------------------------------- */

/* A headline figure with an optional icon, delta and sparkline. */
inline void metric(ContextRef ui, zstring label_text, zstring value,
                   const MetricOptions* opts = nullptr) {
    cui_metric_ex(ui.get(), label_text.c_str(), value.c_str(), opts);
}

/* A labelled bar against a total: "Storage 18.4 of 20 GB". */
inline void meter(ContextRef ui, zstring label_text, float used, float total, zstring unit) {
    cui_meter(ui.get(), label_text.c_str(), used, total, unit.c_str());
}

/* A circular gauge with a value under it. */
inline void gauge(ContextRef ui, zstring label_text, float value, float size) {
    cui_gauge(ui.get(), label_text.c_str(), value, size);
}

/* Scrolls a named scroll container to y next frame. */
inline void scroll_to(ContextRef ui, zstring scroll_id, float y) {
    cui_scroll_to(ui.get(), scroll_id.c_str(), y);
}

/* A canvas you paint yourself. user must describe data that is trivially
 * copyable and user_size the size of that data; see cui_canvas. */
inline CanvasResult canvas(ContextRef ui, zstring id, cui_size width, cui_size height,
                           cui_paint_fn paint, const void* user, std::size_t user_size) {
    return cui_canvas(ui.get(), id.c_str(), width, height, paint, user, user_size);
}

/* The same canvas with focus and input options. With focusable it is a tab stop
 * that Enter or Space clicks; with component_input the app routes keys to it
 * instead. A zeroed CanvasOptions behaves like ccui::canvas. */
inline CanvasResult canvas(ContextRef ui, zstring id, cui_size width, cui_size height,
                           cui_paint_fn paint, const void* user, std::size_t user_size,
                           const CanvasOptions& opts) {
    return cui_canvas_ex(ui.get(), id.c_str(), width, height, paint, user, user_size, &opts);
}

/* Called from a canvas paint callback: the part of the canvas that takes the
 * wheel, so an enclosing scroll area does not. Give the region an id of its
 * own, not the canvas's. */
inline void wheel_region(ContextRef ui, cui_id id, cui_rect rect) {
    cui_wheel_region(ui.get(), id, rect);
}

/* The wheel aimed at a wheel region this frame, in lines with +y up, consumed.
 * Call it once per frame and only in a scope where the canvas is enabled. */
inline bool wheel_take(ContextRef ui, cui_id id, cui_vec2& delta) {
    return cui_wheel_take(ui.get(), id, &delta);
}

/* Rows the user can drag into a new order. Call end() to learn whether the
 * order changed; it is also closed by the destructor. */
inline ReorderScope reorder(ContextRef ui, zstring id, int* order, int count) {
    return ReorderScope(ui, id, order, count);
}

/* A row of reorderable items. Always ends. */
inline Scope reorder_item(ContextRef ui, int position) {
    cui_reorder_item_begin(ui.get(), position);
    return Scope(ui.get(), &cui_reorder_item_end);
}

/* A virtualized list: begin/first and last are written for the visible rows. */
inline Scope virtual_list(ContextRef ui, zstring id, int count, float row_height, cui_size height,
                          int& first, int& last) {
    cui_virtual_list_begin(ui.get(), id.c_str(), count, row_height, height, &first, &last);
    return Scope(ui.get(), &cui_virtual_list_end);
}

/* A disclosure cell inside a table row. */
inline bool tree_cell(ContextRef ui, zstring label_text, int depth, bool has_children, bool* open,
                      const char* icon) {
    return cui_tree_cell(ui.get(), label_text.c_str(), depth, has_children, open, icon);
}

/* ------------------------------------------------------------------------- */
/* Actions                                                                   */
/* ------------------------------------------------------------------------- */

inline Scope button_group(ContextRef ui) {
    cui_button_group_begin(ui.get());
    return Scope(ui.get(), &cui_button_group_end);
}

/* Requires holding the pointer until the button fills; returns true on release. */
inline bool hold_button(ContextRef ui, zstring label_text, const HoldOptions* opts = nullptr) {
    return cui_hold_button_ex(ui.get(), label_text.c_str(), opts);
}

/* Radio buttons drawn as cards, with a title and a description each. */
inline bool radio_cards(ContextRef ui, zstring id, const Choice* choices, int count, int& index,
                        const RadioCardsOptions* opts = nullptr) {
    return cui_radio_cards_ex(ui.get(), id.c_str(), choices, count, &index, opts);
}

inline bool tag_input(ContextRef ui, zstring id, char* buf, std::size_t cap,
                      const TagOptions* opts = nullptr) {
    return cui_tag_input_ex(ui.get(), id.c_str(), buf, cap, opts);
}

template <std::size_t N>
inline bool tag_input(ContextRef ui, zstring id, char (&buf)[N], const TagOptions* opts = nullptr) {
    return cui_tag_input_ex(ui.get(), id.c_str(), buf, N, opts);
}

/* A one-time code box; length digits. */
inline bool otp_input(ContextRef ui, zstring id, char* code, int length) {
    return cui_otp_input(ui.get(), id.c_str(), code, length);
}

/* 0..4, from the text the user typed. */
inline int password_strength(ContextRef ui, zstring password) {
    return cui_password_strength(ui.get(), password.c_str());
}

/* One action plus a menu of related ones: returns the menu index, or -1. */
inline int split_button(ContextRef ui, zstring label_text, const char* const* items, int count,
                        const SplitButtonOptions* opts = nullptr) {
    return cui_split_button_ex(ui.get(), label_text.c_str(), items, count, opts);
}

inline bool toggle_group(ContextRef ui, zstring id, const char* const* labels, int count,
                         bool* values, const ToggleGroupOptions* opts = nullptr) {
    return cui_toggle_group_ex(ui.get(), id.c_str(), labels, count, values, opts);
}

/* Two step confirmation: the first click asks, the second confirms. */
inline bool confirm_button(ContextRef ui, zstring label_text, const ConfirmOptions* opts = nullptr) {
    return cui_confirm_button_ex(ui.get(), label_text.c_str(), opts);
}

/* A button whose label follows a task's state (idle, busy, success). */
inline bool status_button(ContextRef ui, zstring label_text, cui_status status,
                          const StatusButtonOptions* opts = nullptr) {
    return cui_status_button_ex(ui.get(), label_text.c_str(), status, opts);
}

/* Emoji reactions with rolling counts: returns the chosen index, or -1. */
inline int reactions(ContextRef ui, zstring id, Reaction* items, int count) {
    return cui_reactions(ui.get(), id.c_str(), items, count);
}

/* A light/dark switch; with_system adds a third "System" option. */
inline bool theme_switcher(ContextRef ui, int& mode, bool with_system = true) {
    return cui_theme_switcher(ui.get(), &mode, with_system);
}

/* One button that morphs between sun and moon. */
inline bool theme_toggle(ContextRef ui) { return cui_theme_toggle(ui.get()); }

/* A floating action button that fans out actions: returns the chosen index. */
inline int speed_dial(ContextRef ui, zstring id, const SpeedAction* actions, int count,
                      const SpeedDialOptions* opts = nullptr) {
    return cui_speed_dial_ex(ui.get(), id.c_str(), actions, count, opts);
}

/* A row that reveals actions when dragged; end() returns the chosen one. */
inline SwipeScope swipe_item(ContextRef ui, zstring id, const SwipeAction* left, int left_count,
                             const SwipeAction* right, int right_count) {
    return SwipeScope(ui, id, left, left_count, right, right_count);
}

/* ------------------------------------------------------------------------- */
/* Smart inputs and pickers                                                  */
/* ------------------------------------------------------------------------- */

inline int inline_edit(ContextRef ui, zstring id, char* buf, std::size_t cap,
                       const InlineEditOptions* opts = nullptr) {
    return cui_inline_edit_ex(ui.get(), id.c_str(), buf, cap, opts);
}

template <std::size_t N>
inline int inline_edit(ContextRef ui, zstring id, char (&buf)[N],
                       const InlineEditOptions* opts = nullptr) {
    return cui_inline_edit_ex(ui.get(), id.c_str(), buf, N, opts);
}

/* Drag sideways to change the value; Shift is fine, click to type. */
inline bool scrub(ContextRef ui, zstring label_text, float& value, float min, float max,
                  const ScrubOptions* opts = nullptr) {
    return cui_scrub_ex(ui.get(), label_text.c_str(), &value, min, max, opts);
}

inline bool money_input(ContextRef ui, zstring id, double& value,
                        const MoneyOptions* opts = nullptr) {
    return cui_money_input_ex(ui.get(), id.c_str(), &value, opts);
}

inline bool shortcut_recorder(ContextRef ui, zstring id, KeyCombo& combo,
                              const ShortcutRecorderOptions* opts = nullptr) {
    return cui_shortcut_recorder_ex(ui.get(), id.c_str(), &combo, opts);
}

/* Returns the chosen emoji, or nullptr. */
inline const char* emoji_picker(ContextRef ui, zstring id,
                                const EmojiPickerOptions* opts = nullptr) {
    return cui_emoji_picker_ex(ui.get(), id.c_str(), opts);
}

inline bool multi_select(ContextRef ui, zstring id, const char* const* items, int count,
                         bool* selected, const MultiSelectOptions* opts = nullptr) {
    return cui_multi_select_ex(ui.get(), id.c_str(), items, count, selected, opts);
}

inline bool date_range_picker(ContextRef ui, zstring id, DateRange& range,
                              const DateRangeOptions* opts = nullptr) {
    return cui_date_range_picker_ex(ui.get(), id.c_str(), &range, opts);
}

inline bool range_calendar(ContextRef ui, zstring id, DateRange& range, int months) {
    return cui_range_calendar(ui.get(), id.c_str(), &range, months);
}

inline bool time_picker(ContextRef ui, zstring id, int& hour, int& minute,
                        const TimeOptions* opts = nullptr) {
    return cui_time_picker_ex(ui.get(), id.c_str(), &hour, &minute, opts);
}

inline bool wheel_picker(ContextRef ui, zstring id, const char* const* items, int count, int& index,
                         const WheelOptions* opts = nullptr) {
    return cui_wheel_picker_ex(ui.get(), id.c_str(), items, count, &index, opts);
}

inline bool time_dial(ContextRef ui, zstring id, int& hour, int& minute, float size) {
    return cui_time_dial(ui.get(), id.c_str(), &hour, &minute, size);
}

inline bool ruler_slider(ContextRef ui, zstring label_text, float& value, float min, float max,
                         const RulerOptions* opts = nullptr) {
    return cui_ruler_slider_ex(ui.get(), label_text.c_str(), &value, min, max, opts);
}

inline bool histogram_slider(ContextRef ui, zstring label_text, const float* bins, int bin_count,
                             float& lo, float& hi, float min, float max,
                             const HistogramOptions* opts = nullptr) {
    return cui_histogram_slider_ex(ui.get(), label_text.c_str(), bins, bin_count, &lo, &hi, min, max,
                                   opts);
}

/* ------------------------------------------------------------------------- */
/* Capture                                                                   */
/* ------------------------------------------------------------------------- */

/* Returns how many files were dropped on it this frame. */
inline int dropzone(ContextRef ui, zstring id, const DropzoneOptions* opts = nullptr) {
    return cui_dropzone_ex(ui.get(), id.c_str(), opts);
}

inline const char* dropped_file(ContextRef ui, int index) {
    return cui_dropped_file(ui.get(), index);
}

/* Drop or pick an image; writes into *image and returns the event count. */
inline int avatar_upload(ContextRef ui, zstring id, zstring name, cui_texture* image, float size) {
    return cui_avatar_upload(ui.get(), id.c_str(), name.c_str(), image, size);
}

inline bool signature_pad(ContextRef ui, zstring id, const SignatureOptions* opts = nullptr) {
    return cui_signature_pad_ex(ui.get(), id.c_str(), opts);
}

/* ------------------------------------------------------------------------- */
/* Disclosure and feedback                                                   */
/* ------------------------------------------------------------------------- */

/* Returns true when the banner's action was clicked. */
inline bool banner(ContextRef ui, zstring text, bool& open, const BannerOptions* opts = nullptr) {
    return cui_banner_ex(ui.get(), text.c_str(), &open, opts);
}

inline Scope hover_card(ContextRef ui, zstring id, const HoverCardOptions* opts = nullptr) {
    return scope_if(cui_hover_card_begin(ui.get(), id.c_str(), opts), ui.get(), &cui_hover_card_end);
}

inline bool confirm_popover(ContextRef ui, zstring id, const ConfirmPopoverOptions* opts = nullptr) {
    return cui_confirm_popover_ex(ui.get(), id.c_str(), opts);
}

inline bool expandable_text(ContextRef ui, zstring id, zstring text,
                            const ExpandableTextOptions* opts = nullptr) {
    return cui_expandable_text_ex(ui.get(), id.c_str(), text.c_str(), opts);
}

inline Scope expandable_card(ContextRef ui, zstring title, bool& open,
                             const ExpandableCardOptions* opts = nullptr) {
    return scope_if(cui_expandable_card_begin(ui.get(), title.c_str(), &open, opts), ui.get(),
                    &cui_expandable_card_end);
}

inline void countdown(ContextRef ui, zstring id, double seconds_left,
                      const CountdownOptions* opts = nullptr) {
    cui_countdown_ex(ui.get(), id.c_str(), seconds_left, opts);
}

/* The next open step's index, or -1. */
inline int checklist(ContextRef ui, zstring id, CheckStep* steps, int count,
                     const ChecklistOptions* opts = nullptr) {
    return cui_checklist_ex(ui.get(), id.c_str(), steps, count, opts);
}

/* A table of contents bound to a scroll container; returns the clicked index. */
inline int toc(ContextRef ui, zstring scroll_id, const TocItem* items, int count) {
    return cui_toc(ui.get(), scroll_id.c_str(), items, count);
}

inline void toc_anchor(ContextRef ui, zstring anchor) {
    cui_toc_anchor(ui.get(), anchor.c_str());
}

/* ------------------------------------------------------------------------- */
/* Data display                                                              */
/* ------------------------------------------------------------------------- */

inline bool filter_bar(ContextRef ui, zstring id, const FilterField* fields, int count,
                       std::uint32_t* selected, char* search, std::size_t search_cap) {
    return cui_filter_bar(ui.get(), id.c_str(), fields, count, selected, search, search_cap);
}

/* Opens a data grid and builds rows while it is active:
 *
 *     auto grid = ccui::data_grid(ui, "people", columns, 5, 2000, first, last);
 *     if (grid) { for (int r = first; r < last; ++r) { ... } }
 */
inline DataGridScope data_grid(ContextRef ui, zstring id, const GridColumn* columns,
                               int column_count, int row_count, int& first, int& last,
                               const GridOptions* opts = nullptr) {
    return DataGridScope(ui, id, columns, column_count, row_count, &first, &last, opts);
}

inline bool data_grid_row(ContextRef ui, int row) { return cui_data_grid_row(ui.get(), row); }
inline void data_grid_cell(ContextRef ui) { cui_data_grid_cell(ui.get()); }

inline void data_grid_cell_text(ContextRef ui, zstring text) {
    cui_data_grid_cell_text(ui.get(), text.c_str());
}

inline bool data_grid_edit(ContextRef ui, char* buf, std::size_t cap) {
    return cui_data_grid_edit(ui.get(), buf, cap);
}

inline bool data_grid_cell_edit(ContextRef ui, char* buf, std::size_t cap) {
    return cui_data_grid_cell_edit(ui.get(), buf, cap);
}

/* A tree table over your node array: a data grid whose rows have parents. Build
 * rows with tree_table_row/name/cell while it is open, then call end() for the
 * events; with TreeTableOptions::draggable, a drop arrives there and
 * ccui::tree_move relinks the nodes.
 *
 *     auto table = ccui::tree_table(ui, "files", columns, 3, nodes, count, &opts);
 *     for (int n; (n = ccui::tree_table_row(ui)) >= 0;) {
 *         ccui::tree_table_name(ui, labels[n], icons[n]);
 *         ccui::data_grid_cell_text(ui, sizes[n]);
 *     }
 *     const TreeTableEvents events = table.end();
 */
inline TreeTableScope tree_table(ContextRef ui, zstring id, const GridColumn* columns,
                                 int column_count, TreeNode* nodes, int node_count,
                                 const TreeTableOptions* opts = nullptr) {
    return TreeTableScope(ui, id, columns, column_count, nodes, node_count, opts);
}

/* The next visible row's node index, or -1 at the end. */
inline int tree_table_row(ContextRef ui) { return cui_tree_table_row(ui.get()); }
inline void tree_table_name(ContextRef ui, zstring label_text, zstring icon_name) {
    cui_tree_table_name(ui.get(), label_text.c_str(), icon_name.c_str());
}
/* The depth of the current row, 0 at the top. */
inline int tree_table_depth(ContextRef ui) { return cui_tree_table_depth(ui.get()); }

/* Sorts every sibling list in place and returns the new first top level node. */
inline int tree_sort(TreeNode* nodes, int node_count, int root,
                     int (*cmp)(void*, int, int), void* user = nullptr) {
    return cui_tree_sort(nodes, node_count, root, cmp, user);
}

/* Moves nodes, each with its subtree, before, into or after target, and returns
 * the new first top level node. `where` is CUI_TREE_DROP_BEFORE, _INSIDE or
 * _AFTER. */
inline int tree_move(TreeNode* nodes, int node_count, int root, const int* move, int move_count,
                     int target, int where) {
    return cui_tree_move(nodes, node_count, root, move, move_count, target, where);
}

/* The context menu of tree table `id`, built after its end() every frame. The
 * scope is active while it is open and `node` holds the node it opened for; a
 * right click on a row or Shift+F10 opens it, and it closes when its node is
 * hidden or removed. */
inline Scope tree_table_menu(ContextRef ui, zstring id, int& node) {
    return scope_if(cui_tree_table_menu_begin(ui.get(), id.c_str(), &node), ui.get(),
                    &cui_tree_table_menu_end);
}

/* ------------------------------------------------------------------------- */
/* Code and JSON                                                             */
/* ------------------------------------------------------------------------- */

inline void code_block(ContextRef ui, zstring id, zstring code_text,
                       const CodeOptions* opts = nullptr) {
    cui_code_block_ex(ui.get(), id.c_str(), code_text.c_str(), opts);
}

inline bool json_view(ContextRef ui, zstring id, zstring json, const JsonOptions* opts = nullptr) {
    return cui_json_view_ex(ui.get(), id.c_str(), json.c_str(), opts);
}

/* The path ("items[2].name") and the decoded text of the value selected by a
 * click in the JSON viewer. Call in the viewer's id scope. */
inline const char* json_view_selected_path(ContextRef ui, zstring id) noexcept {
    return cui_json_view_selected_path(ui.get(), id.c_str());
}
inline const char* json_view_selected_value(ContextRef ui, zstring id) noexcept {
    return cui_json_view_selected_value(ui.get(), id.c_str());
}

/* ------------------------------------------------------------------------- */
/* Conversation, social and media                                            */
/* ------------------------------------------------------------------------- */

/* IDs must be unique per comment across the app. */
inline int comment(ContextRef ui, zstring id, zstring author, zstring text,
                   const CommentOptions* opts = nullptr) {
    return cui_comment_ex(ui.get(), id.c_str(), author.c_str(), text.c_str(), opts);
}

inline void presence(ContextRef ui, zstring id, const PresenceUser* users, int count,
                     int max_visible, float size) {
    cui_presence(ui.get(), id.c_str(), users, count, max_visible, size);
}

inline void counter(ContextRef ui, zstring id, double value,
                    const CounterOptions* opts = nullptr) {
    cui_counter_ex(ui.get(), id.c_str(), value, opts);
}

inline void ticker(ContextRef ui, zstring id, const TickerItem* items, int count,
                   const TickerOptions* opts = nullptr) {
    cui_ticker_ex(ui.get(), id.c_str(), items, count, opts);
}

/* Always ends: build every slide between begin and end. */
inline Scope carousel(ContextRef ui, zstring id, int count, int& index,
                      const CarouselOptions* opts = nullptr) {
    (void)cui_carousel_begin(ui.get(), id.c_str(), count, &index, opts);
    return Scope(ui.get(), &cui_carousel_end);
}

inline Scope carousel_slide(ContextRef ui) {
    cui_carousel_slide_begin(ui.get());
    return Scope(ui.get(), &cui_carousel_slide_end);
}

inline bool image_viewer(ContextRef ui, zstring id, cui_texture texture, int image_w, int image_h,
                         ImageView& view, const ImageViewerOptions* opts = nullptr) {
    return cui_image_viewer_ex(ui.get(), id.c_str(), texture, image_w, image_h, &view, opts);
}

inline bool cropper(ContextRef ui, zstring id, cui_texture texture, int image_w, int image_h,
                    cui_rect& crop, const CropperOptions* opts = nullptr) {
    return cui_cropper_ex(ui.get(), id.c_str(), texture, image_w, image_h, &crop, opts);
}

inline bool image_compare(ContextRef ui, zstring id, cui_texture before, cui_texture after,
                          float& pos, const CompareOptions* opts = nullptr) {
    return cui_image_compare_ex(ui.get(), id.c_str(), before, after, &pos, opts);
}

/* A deck of cards; flick the top one away and end() reports which way. */
inline CardStackScope card_stack(ContextRef ui, zstring id, int count,
                                 const CardStackOptions* opts = nullptr) {
    return CardStackScope(ui, id, count, opts);
}

inline Scope card_stack_item(ContextRef ui, int depth) {
    cui_card_stack_item_begin(ui.get(), depth);
    return Scope(ui.get(), &cui_card_stack_item_end);
}

/* ------------------------------------------------------------------------- */
/* Planning                                                                  */
/* ------------------------------------------------------------------------- */

inline KanbanScope kanban(ContextRef ui, zstring id) { return KanbanScope(ui, id); }

inline KanbanColumnScope kanban_column(ContextRef ui, zstring title, int card_count,
                                       const KanbanColumnOptions* opts = nullptr) {
    return KanbanColumnScope(ui, title, card_count, opts);
}

inline KanbanCardScope kanban_card(ContextRef ui, int card_id) {
    return KanbanCardScope(ui, card_id);
}

/* The index of a clicked event, or -1. */
inline int week_calendar(ContextRef ui, zstring id, cui_date week_start, CalEvent* events,
                         int count, const WeekOptions* opts = nullptr) {
    return cui_week_calendar_ex(ui.get(), id.c_str(), week_start, events, count, opts);
}

inline MonthResult month_calendar(ContextRef ui, zstring id, cui_date& month,
                                  const MonthEvent* events, int count,
                                  const MonthOptions* opts = nullptr) {
    return cui_month_calendar_ex(ui.get(), id.c_str(), &month, events, count, opts);
}

inline int gantt(ContextRef ui, zstring id, GanttTask* tasks, int count, cui_date origin, int days,
                 const GanttOptions* opts = nullptr) {
    return cui_gantt_ex(ui.get(), id.c_str(), tasks, count, origin, days, opts);
}

/* ------------------------------------------------------------------------- */
/* Board                                                                     */
/* ------------------------------------------------------------------------- */

/* A canvas of freely placed boxes joined by lines. Pan and zoom live in `view`;
 * you own the items, their rects and the links. The scope is active while the
 * board is open, not inside another board. Read the event queries right after
 * it opens so an item that was removed is not built in that frame. Close the
 * board's block before calling board_menu, which goes after the board. */
inline Scope board(ContextRef ui, zstring id, NodeView& view, const BoardOptions* opts = nullptr) {
    return scope_if(cui_board_begin_ex(ui.get(), id.c_str(), &view, opts), ui.get(),
                    &cui_board_end);
}

/* An item at rect in canvas points, moved and resized in place. Active only
 * while the item is in view; build its content inside the scope. */
inline Scope board_item(ContextRef ui, int item_id, cui_rect& rect,
                        const BoardItemOptions* opts = nullptr) {
    return scope_if(cui_board_item_begin_ex(ui.get(), item_id, &rect, opts), ui.get(),
                    &cui_board_item_end);
}

/* Whether the item is selected. */
inline bool board_selected(ContextRef ui, int item_id) {
    return cui_board_selected(ui.get(), item_id);
}

/* A curved, straight or elbow line between two items; returns true while it is
 * selected. */
inline bool board_link(ContextRef ui, int link_id, int from_item, int to_item,
                       const BoardLinkOptions* opts = nullptr) {
    return cui_board_link_ex(ui.get(), link_id, from_item, to_item, opts);
}

/* What the user deleted, one id per call. Call right after the board opens. */
inline bool board_item_deleted(ContextRef ui, int& item_id) {
    return cui_board_item_deleted(ui.get(), &item_id);
}
inline bool board_link_removed(ContextRef ui, int& link_id) {
    return cui_board_link_removed(ui.get(), &link_id);
}
/* A line whose editable label was kept, one per call, in the next frame. */
inline bool board_label_changed(ContextRef ui, int& link_id) {
    return cui_board_label_changed(ui.get(), &link_id);
}
/* A line pulled from a handle onto another item. */
inline bool board_link_created(ContextRef ui, int& from_item, int& to_item) {
    return cui_board_link_created(ui.get(), &from_item, &to_item);
}
/* A line pulled from a handle onto the empty canvas at x, y (canvas points). */
inline bool board_link_dropped(ContextRef ui, int& from_item, float& x, float& y) {
    return cui_board_link_dropped(ui.get(), &from_item, &x, &y);
}
/* An item double-clicked or activated with Enter, or the empty canvas
 * double-clicked (item_id -1, with the canvas point). */
inline bool board_activated(ContextRef ui, int& item_id, float& x, float& y) {
    return cui_board_activated(ui.get(), &item_id, &x, &y);
}

/* The context menu of board `id`, built after the board's scope has closed.
 * Active while open, with what it is for in target. */
inline Scope board_menu(ContextRef ui, zstring id, BoardTarget& target) {
    return scope_if(cui_board_menu_begin(ui.get(), id.c_str(), &target), ui.get(),
                    &cui_board_menu_end);
}

/* ------------------------------------------------------------------------- */
/* Charts and visualization                                                  */
/* ------------------------------------------------------------------------- */

inline void line_chart(ContextRef ui, zstring id, const Series* series, int count,
                       const ChartOptions* opts = nullptr) {
    cui_line_chart_ex(ui.get(), id.c_str(), series, count, opts);
}

inline void bar_chart(ContextRef ui, zstring id, const Series* series, int count,
                      const ChartOptions* opts = nullptr) {
    cui_bar_chart_ex(ui.get(), id.c_str(), series, count, opts);
}

inline void donut_chart(ContextRef ui, zstring id, const float* values, const char* const* labels,
                        int count, const ChartOptions* opts = nullptr) {
    cui_donut_chart_ex(ui.get(), id.c_str(), values, labels, count, opts);
}

inline void sparkline(ContextRef ui, const float* values, int count, cui_size width, float height,
                      cui_color color) {
    cui_sparkline(ui.get(), values, count, width, height, color);
}

inline int heatmap(ContextRef ui, zstring id, const float* values, int rows, int cols,
                   const HeatmapOptions* opts = nullptr) {
    return cui_heatmap_ex(ui.get(), id.c_str(), values, rows, cols, opts);
}

inline int calendar_heatmap(ContextRef ui, zstring id, cui_date start, const float* values, int days,
                            const CalendarHeatmapOptions* opts = nullptr) {
    return cui_calendar_heatmap_ex(ui.get(), id.c_str(), start, values, days, opts);
}

inline int treemap(ContextRef ui, zstring id, const VizItem* items, int count,
                   const TreemapOptions* opts = nullptr) {
    return cui_treemap_ex(ui.get(), id.c_str(), items, count, opts);
}

inline int radar_chart(ContextRef ui, zstring id, const Series* series, int count,
                       const char* const* axes, int axis_count,
                       const RadarOptions* opts = nullptr) {
    return cui_radar_chart_ex(ui.get(), id.c_str(), series, count, axes, axis_count, opts);
}

inline int funnel(ContextRef ui, zstring id, const VizItem* stages, int count,
                  const FunnelOptions* opts = nullptr) {
    return cui_funnel_ex(ui.get(), id.c_str(), stages, count, opts);
}

inline int sankey(ContextRef ui, zstring id, const char* const* nodes, int node_count,
                  const SankeyLink* links, int link_count, const SankeyOptions* opts = nullptr) {
    return cui_sankey_ex(ui.get(), id.c_str(), nodes, node_count, links, link_count, opts);
}

inline int waffle(ContextRef ui, zstring id, const VizItem* items, int count,
                  const WaffleOptions* opts = nullptr) {
    return cui_waffle_ex(ui.get(), id.c_str(), items, count, opts);
}

inline int split_bar(ContextRef ui, zstring id, const VizItem* items, int count,
                     const SplitBarOptions* opts = nullptr) {
    return cui_split_bar_ex(ui.get(), id.c_str(), items, count, opts);
}

inline int bar_list(ContextRef ui, zstring id, const VizItem* items, int count,
                    const BarListOptions* opts = nullptr) {
    return cui_bar_list_ex(ui.get(), id.c_str(), items, count, opts);
}

inline int activity_rings(ContextRef ui, zstring id, const VizItem* rings, int count,
                          const RingsOptions* opts = nullptr) {
    return cui_activity_rings_ex(ui.get(), id.c_str(), rings, count, opts);
}

inline int scatter_chart(ContextRef ui, zstring id, const ScatterSeries* series, int count,
                         const ScatterOptions* opts = nullptr) {
    return cui_scatter_chart_ex(ui.get(), id.c_str(), series, count, opts);
}

inline void radial_gauge(ContextRef ui, zstring id, float value, float min, float max,
                         const RadialGaugeOptions* opts = nullptr) {
    cui_radial_gauge_ex(ui.get(), id.c_str(), value, min, max, opts);
}

inline int candlestick(ContextRef ui, zstring id, const Candle* candles, int count,
                       const CandlestickOptions* opts = nullptr) {
    return cui_candlestick_ex(ui.get(), id.c_str(), candles, count, opts);
}

/* A stacked usage bar whose parts differ in color and in dot density, so it
 * still reads in grayscale. Returns the part shown, or -1. */
inline int pattern_meter(ContextRef ui, zstring id, const MeterPart* parts, int count,
                         const PatternMeterOptions* opts = nullptr) {
    return cui_pattern_meter_ex(ui.get(), id.c_str(), parts, count, opts);
}

/* ------------------------------------------------------------------------- */
/* Instruments                                                               */
/* ------------------------------------------------------------------------- */

/* A dot-matrix chart: values drawn as a grid of dots, lit up to each column's
 * value and dim above it. Returns the sample under the pointer or the keyboard
 * cursor and whether the plot was clicked, so an app can add something at
 * result.x. Line and bar charts take the same ChartAnnotation array in
 * ChartOptions; the dot chart takes it in DotChartOptions. */
inline DotChartResult dot_chart(ContextRef ui, zstring id, const DotSeries* series, int series_count,
                                int count, const DotChartOptions* opts = nullptr) {
    return cui_dot_chart_ex(ui.get(), id.c_str(), series, series_count, count, opts);
}

/* Moments on a time axis as dots: the user drags one, adds one with a click and
 * removes one with a double-click. times and count are yours; the track edits
 * them in place, keeps them sorted and never grows past capacity. */
inline EventTrackResult event_track(ContextRef ui, zstring id, double* times, int& count,
                                    int capacity, double min, double max,
                                    const EventTrackOptions* opts = nullptr) {
    return cui_event_track_ex(ui.get(), id.c_str(), times, &count, capacity, min, max, opts);
}

/* One figure as an instrument shows it: a label, the value in the monospaced
 * font with its unit, and a muted line of context. */
inline void readout(ContextRef ui, zstring label_text, zstring value,
                    const ReadoutOptions* opts = nullptr) {
    cui_readout_ex(ui.get(), label_text.c_str(), value.c_str(), opts);
}

/* Text in a 5 by 7 dot font. It shrinks to fit a narrow box, or scrolls with
 * marquee set. */
inline void dot_display(ContextRef ui, zstring text, const DotDisplayOptions* opts = nullptr) {
    cui_dot_display_ex(ui.get(), text.c_str(), opts);
}

/* ------------------------------------------------------------------------- */
/* Toolbar                                                                   */
/* ------------------------------------------------------------------------- */

/* A row of compact icon buttons, toggles, separators and small text buttons.
 * Items that do not fit fold into a "more" menu. ToolbarOptions::style picks
 * the plain strip, the grouped pill or the floating pill. */
inline Scope toolbar(ContextRef ui, zstring id, const ToolbarOptions* opts = nullptr) {
    cui_toolbar_begin(ui.get(), id.c_str(), opts);
    return Scope(ui.get(), &cui_toolbar_end);
}

/* A raised group of items: a well in the grouped style, a separator elsewhere. */
inline Scope toolbar_group(ContextRef ui) {
    cui_toolbar_group_begin(ui.get());
    return Scope(ui.get(), &cui_toolbar_group_end);
}

/* A compact button. Pass a nullptr icon with ToolOptions::label to show text. */
inline bool toolbar_button(ContextRef ui, zstring icon_name, const ToolOptions* opts = nullptr) {
    return cui_toolbar_button_ex(ui.get(), icon_name.c_str(), opts);
}

inline void toolbar_separator(ContextRef ui) { cui_toolbar_separator(ui.get()); }
inline void toolbar_spacer(ContextRef ui) { cui_toolbar_spacer(ui.get()); }

/* An inset set of icons of which one is on; Left and Right move the choice. */
inline bool toolbar_radio(ContextRef ui, zstring id, const char* const* icons, int count,
                          int& index, const ToolbarRadioOptions* opts = nullptr) {
    return cui_toolbar_radio_ex(ui.get(), id.c_str(), icons, count, &index, opts);
}

inline bool toolbar_radio(ContextRef ui, zstring id, std::initializer_list<const char*> icons,
                          int& index, const ToolbarRadioOptions* opts = nullptr) {
    return cui_toolbar_radio_ex(ui.get(), id.c_str(), icons.begin(),
                                static_cast<int>(icons.size()), &index, opts);
}

/* The main action at the end of a grouped toolbar. */
inline bool toolbar_primary(ContextRef ui, zstring icon_name, const ToolOptions* opts = nullptr) {
    return cui_toolbar_primary_ex(ui.get(), icon_name.c_str(), opts);
}

/* A small picker that steps through its choices on each click ("1x", "2x"). */
inline bool toolbar_cycle(ContextRef ui, zstring id, const char* const* items, int count,
                          int& index, const ToolOptions* opts = nullptr) {
    return cui_toolbar_cycle_ex(ui.get(), id.c_str(), items, count, &index, opts);
}

inline bool toolbar_cycle(ContextRef ui, zstring id, std::initializer_list<const char*> items,
                          int& index, const ToolOptions* opts = nullptr) {
    return cui_toolbar_cycle_ex(ui.get(), id.c_str(), items.begin(),
                                static_cast<int>(items.size()), &index, opts);
}

/* The corner mark that says the previous button opens a flyout or a menu. */
inline void flyout_mark(ContextRef ui) { cui_flyout_mark(ui.get()); }

/* ------------------------------------------------------------------------- */
/* Creative controls                                                         */
/* ------------------------------------------------------------------------- */

/* An icon, a label and a tinted fill for one of the tag states, or your own
 * icon and tone. A removable tag returns true when it is clicked or removed
 * with the keyboard. */
inline bool status_tag(ContextRef ui, zstring label_text, cui_tag_status status,
                       const StatusTagOptions* opts = nullptr) {
    return cui_status_tag_ex(ui.get(), label_text.c_str(), status, opts);
}

/* A whole split into two named parts, with a draggable bar between them.
 * `ratio` is the first part's share, 0..1. */
inline bool ratio_slider(ContextRef ui, zstring first, zstring second, float& ratio,
                         const RatioSliderOptions* opts = nullptr) {
    return cui_ratio_slider_ex(ui.get(), first.c_str(), second.c_str(), &ratio, opts);
}

/* A slider whose track is the value itself: a hue wheel, a white balance, an
 * opacity, or your own stops. Returns CUI_WELL_CHANGED / CUI_WELL_ACTION. */
inline int gradient_slider(ContextRef ui, zstring label_text, float& value, float min, float max,
                           const GradientSliderOptions* opts = nullptr) {
    return cui_gradient_slider_ex(ui.get(), label_text.c_str(), &value, min, max, opts);
}

/* A few discrete stops the thumb snaps and glides between. Returns CUI_WELL_*. */
inline int step_slider(ContextRef ui, zstring label_text, int& value, int min, int max,
                       const StepSliderOptions* opts = nullptr) {
    return cui_step_slider_ex(ui.get(), label_text.c_str(), &value, min, max, opts);
}

/* A joined row of swatches: a click locks one, and the shuffle recolor the rest
 * from PaletteStripOptions::seed. Returns CUI_WELL_*. */
inline int palette_strip(ContextRef ui, zstring label_text, cui_color* colors, bool* locked,
                         int count, const PaletteStripOptions* opts = nullptr) {
    return cui_palette_strip_ex(ui.get(), label_text.c_str(), colors, locked, count, opts);
}

/* Each choice drawn as a rectangle of its own proportions with its ratio. */
inline bool aspect_picker(ContextRef ui, zstring label_text, int& index,
                          const AspectPickerOptions* opts = nullptr) {
    return cui_aspect_picker_ex(ui.get(), label_text.c_str(), &index, opts);
}

/* A compact segmented choice and the icon button of the action it feeds.
 * Returns CUI_WELL_*. */
inline int option_action(ContextRef ui, zstring label_text, const char* const* items, int count,
                         int& index, zstring icon_name,
                         const OptionActionOptions* opts = nullptr) {
    return cui_option_action_ex(ui.get(), label_text.c_str(), items, count, &index,
                                icon_name.c_str(), opts);
}

/* A random seed in the monospaced font, with a dice that rolls a new one and a
 * lock. Returns CUI_WELL_*. */
inline int seed_field(ContextRef ui, zstring label_text, std::uint32_t& seed, bool& locked,
                      const SeedFieldOptions* opts = nullptr) {
    return cui_seed_field_ex(ui.get(), label_text.c_str(), &seed, &locked, opts);
}

/* ------------------------------------------------------------------------- */
/* Canvas and bars                                                           */
/* ------------------------------------------------------------------------- */

/* A floating bar that edits the format of a text selection in place. Returns
 * CUI_FORMAT_* flags. */
inline int format_bar(ContextRef ui, zstring id, TextFormat& format,
                      const FormatBarOptions* opts = nullptr) {
    return cui_format_bar_ex(ui.get(), id.c_str(), &format, opts);
}

/* Other people's pointers over the previous component, gliding to each new
 * position. Positions are points, or canvas points under LiveCursorsOptions.view. */
inline void live_cursors(ContextRef ui, zstring id, const LiveUser* users, int count,
                         const LiveCursorsOptions* opts = nullptr) {
    cui_live_cursors_ex(ui.get(), id.c_str(), users, count, opts);
}

/* Who is here, as overlapping avatars, with a ring and level bars for whoever
 * is speaking. */
inline void presence_pill(ContextRef ui, zstring id, const LiveUser* users, int count,
                          const PresencePillOptions* opts = nullptr) {
    cui_presence_pill_ex(ui.get(), id.c_str(), users, count, opts);
}

/* A ring in someone's color around the previous component. */
inline void selection_ring(ContextRef ui, cui_color color,
                           const SelectionRingOptions* opts = nullptr) {
    cui_selection_ring_ex(ui.get(), color, opts);
}

/* A floating zoom rail over the previous component that drives a pan and zoom
 * view. Returns CUI_CANVAS_* flags. */
inline int canvas_controls(ContextRef ui, zstring id, NodeView& view,
                           const CanvasControlsOptions* opts = nullptr) {
    return cui_canvas_controls_ex(ui.get(), id.c_str(), &view, opts);
}

/* A picture cropped to rounded corners with a status chip, a title and a
 * caption. A click, Enter or Space returns true. */
inline bool result_card(ContextRef ui, zstring id, cui_texture image, zstring title,
                        const ResultCardOptions* opts = nullptr) {
    return cui_result_card_ex(ui.get(), id.c_str(), image, title.c_str(), opts);
}

/* A bar that slides up under the previous component while something is
 * selected. Returns the action picked, CUI_SELECTION_CLEARED or
 * CUI_SELECTION_NONE. Pass count 0 with SelectionBarOptions::selected to let it
 * count and clear your flags. */
inline int selection_bar(ContextRef ui, zstring id, int count, const SelectionAction* actions,
                         int action_count, const SelectionBarOptions* opts = nullptr) {
    return cui_selection_bar_ex(ui.get(), id.c_str(), count, actions, action_count, opts);
}

/* ------------------------------------------------------------------------- */
/* Voice                                                                     */
/* ------------------------------------------------------------------------- */

/* A voice drawn as fine dots, 13 rows mirrored around a center line. Without
 * clip the newest levels scroll in at the right; with clip the whole buffer is
 * resampled to fit, and with VoiceWaveOptions::progress it also seeks. */
inline bool voice_wave(ContextRef ui, zstring id, const float* levels, int count,
                       const VoiceWaveOptions* opts = nullptr) {
    return cui_voice_wave_ex(ui.get(), id.c_str(), levels, count, opts);
}

/* Resamples a clip to `columns` levels the way the clip strip does, for keeping
 * a short waveform with a message. Returns the number written. */
inline int voice_resample(const float* levels, int count, float* out, int columns) {
    return cui_voice_resample(levels, count, out, columns);
}

/* A recorded message in a bubble: play and pause, its waveform as the seek bar,
 * the times and a speed chip. Returns CUI_PLAYER_* flags. */
inline int voice_note(ContextRef ui, zstring id, VoiceNote& note,
                      const VoiceNoteOptions* opts = nullptr) {
    return cui_voice_note_ex(ui.get(), id.c_str(), &note, opts);
}

/* A spoken conversation on one timeline: both voices, a state label, the live
 * transcript and Mute and End. Returns CUI_VOICE_SESSION_* flags. */
inline int voice_session(ContextRef ui, zstring id, cui_voice_state state, const float* levels,
                         int count, const VoiceSessionOptions* opts = nullptr) {
    return cui_voice_session_ex(ui.get(), id.c_str(), state, levels, count, opts);
}

/* ------------------------------------------------------------------------- */
/* Motion, effects and desktop pieces                                        */
/* ------------------------------------------------------------------------- */

inline void shimmer_text(ContextRef ui, zstring text, const TextFxOptions* opts = nullptr) {
    cui_shimmer_text_ex(ui.get(), text.c_str(), opts);
}

inline void text_reveal(ContextRef ui, zstring id, zstring text,
                        const TextFxOptions* opts = nullptr) {
    cui_text_reveal_ex(ui.get(), id.c_str(), text.c_str(), opts);
}

inline void word_rotate(ContextRef ui, zstring id, const char* const* words, int count,
                        float interval, const TextFxOptions* opts = nullptr) {
    cui_word_rotate_ex(ui.get(), id.c_str(), words, count, interval, opts);
}

inline void gradient_text(ContextRef ui, zstring text, const GradientTextOptions* opts = nullptr) {
    cui_gradient_text_ex(ui.get(), text.c_str(), opts);
}

inline void loader(ContextRef ui, const LoaderOptions* opts = nullptr) {
    cui_loader_ex(ui.get(), opts);
}

/* A card with a light that follows the pointer; the scope is always active. */
inline Scope spotlight(ContextRef ui, zstring id, const SpotlightOptions* opts = nullptr) {
    cui_spotlight_begin(ui.get(), id.c_str(), opts);
    return Scope(ui.get(), &cui_spotlight_end);
}

inline Scope dock(ContextRef ui, zstring id, const DockOptions* opts = nullptr) {
    cui_dock_begin(ui.get(), id.c_str(), opts);
    return Scope(ui.get(), &cui_dock_end);
}

inline bool dock_item(ContextRef ui, zstring icon_name, zstring label_text,
                      const DockItemOptions* opts = nullptr) {
    return cui_dock_item_ex(ui.get(), icon_name.c_str(), label_text.c_str(), opts);
}

inline void dock_separator(ContextRef ui) { cui_dock_separator(ui.get()); }

/* A large toggle tile, for quick settings. */
inline bool control_tile(ContextRef ui, zstring label_text, bool& on,
                         const TileOptions* opts = nullptr) {
    return cui_control_tile_ex(ui.get(), label_text.c_str(), &on, opts);
}

/* Returns the player event bits (CUI_PLAYER_*; CUI_PLAYER_SPEED is the voice
 * note's speed chip). */
inline int now_playing(ContextRef ui, zstring id, NowPlaying& np,
                       const NowPlayingOptions* opts = nullptr) {
    return cui_now_playing_ex(ui.get(), id.c_str(), &np, opts);
}

inline bool waveform(ContextRef ui, zstring id, const float* peaks, int count, float& progress,
                     const WaveformOptions* opts = nullptr) {
    return cui_waveform_ex(ui.get(), id.c_str(), peaks, count, &progress, opts);
}

inline bool tab_bar(ContextRef ui, zstring id, const TabBarItem* items, int count, int& selected,
                    const TabBarOptions* opts = nullptr) {
    return cui_tab_bar_ex(ui.get(), id.c_str(), items, count, &selected, opts);
}

/* ------------------------------------------------------------------------- */
/* AI and audio                                                              */
/* ------------------------------------------------------------------------- */

/* Deprecated by CUI 1.5 in favor of ccui::voice_session, ccui::voice_wave and
 * the composer's recorder. Kept so existing code builds. */
inline bool voice_orb(ContextRef ui, zstring id, cui_voice_state state, float level,
                      const VoiceOrbOptions* opts = nullptr) {
    return cui_voice_orb_ex(ui.get(), id.c_str(), state, level, opts);
}

inline bool knob(ContextRef ui, zstring id, float& value, float min, float max,
                 const KnobOptions* opts = nullptr) {
    return cui_knob_ex(ui.get(), id.c_str(), &value, min, max, opts);
}

inline bool fader(ContextRef ui, zstring id, float& value, float min, float max,
                  const FaderOptions* opts = nullptr) {
    return cui_fader_ex(ui.get(), id.c_str(), &value, min, max, opts);
}

inline bool level_meter(ContextRef ui, zstring id, const float* levels, int channels,
                        const LevelMeterOptions* opts = nullptr) {
    return cui_level_meter_ex(ui.get(), id.c_str(), levels, channels, opts);
}

inline int tour(ContextRef ui, zstring id, const TourStep* steps, int count, int& step,
                const TourOptions* opts = nullptr) {
    return cui_tour_ex(ui.get(), id.c_str(), steps, count, &step, opts);
}

/* ------------------------------------------------------------------------- */
/* Files and terminal                                                        */
/* ------------------------------------------------------------------------- */

inline FileBrowserResult file_browser(ContextRef ui, zstring id, char* path, std::size_t cap,
                                      const FileBrowserOptions* opts = nullptr) {
    return cui_file_browser_ex(ui.get(), id.c_str(), path, cap, opts);
}

inline bool file_picker(ContextRef ui, zstring id, bool& open, char* out, std::size_t cap,
                        const FilePickerOptions* opts = nullptr) {
    return cui_file_picker_ex(ui.get(), id.c_str(), &open, out, cap, opts);
}

/* Lists a directory in the shape the file components expect. */
inline int fs_list(void* user, zstring path, FileEntry* out, int cap, char* names,
                   std::size_t names_cap, bool hidden) {
    return cui_fs_list(user, path.c_str(), out, cap, names, names_cap, hidden);
}

inline void terminal_init(TerminalBuffer& buffer, char* text, std::size_t text_cap,
                          TerminalLine* lines, int line_cap) {
    cui_terminal_init(&buffer, text, text_cap, lines, line_cap);
}

/* len -1 writes up to the terminator. */
inline void terminal_write(TerminalBuffer& buffer, zstring data, int len = -1) {
    cui_terminal_write(&buffer, data.c_str(), len);
}

/* printf-style write; the formatted text is copied into the buffer. */
inline void terminal_printf(TerminalBuffer& buffer, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    va_list copy;
    va_copy(copy, args);
    const int size = std::vsnprintf(nullptr, 0, fmt, copy);
    va_end(copy);
    if (size > 0) {
        std::string text(static_cast<std::size_t>(size), '\0');
        std::vsnprintf(text.data(), text.size() + 1, fmt, args);
        cui_terminal_write(&buffer, text.c_str(), size);
    }
    va_end(args);
}

inline void terminal_clear(TerminalBuffer& buffer) { cui_terminal_clear(&buffer); }

inline TerminalResult terminal(ContextRef ui, zstring id, TerminalBuffer& buffer,
                               const TerminalOptions* opts = nullptr) {
    return cui_terminal_ex(ui.get(), id.c_str(), &buffer, opts);
}

/* ------------------------------------------------------------------------- */
/* Developer tools                                                           */
/* ------------------------------------------------------------------------- */

inline bool kv_editor(ContextRef ui, zstring id, KvPair* pairs, int& count, int capacity,
                      const KvEditorOptions* opts = nullptr) {
    return cui_kv_editor_ex(ui.get(), id.c_str(), pairs, &count, capacity, opts);
}

inline ProblemsResult problems(ContextRef ui, zstring id, const Diagnostic* diags, int count,
                               const ProblemsOptions* opts = nullptr) {
    return cui_problems_ex(ui.get(), id.c_str(), diags, count, opts);
}

inline PipelineResult pipeline(ContextRef ui, zstring id, const char* const* stages,
                               int stage_count, const PipelineJob* jobs, int job_count,
                               const PipelineOptions* opts = nullptr) {
    return cui_pipeline_ex(ui.get(), id.c_str(), stages, stage_count, jobs, job_count, opts);
}

inline bool query_builder(ContextRef ui, zstring id, const QueryField* fields, int field_count,
                          QueryNode* nodes, int& count, int capacity,
                          const QueryOptions* opts = nullptr) {
    return cui_query_builder_ex(ui.get(), id.c_str(), fields, field_count, nodes, &count, capacity,
                                opts);
}

inline std::size_t query_text(const QueryField* fields, int field_count, const QueryNode* nodes,
                              int count, char* out, std::size_t cap) {
    return cui_query_text(fields, field_count, nodes, count, out, cap);
}

inline ScheduleResult schedule_picker(ContextRef ui, zstring id, char* cron, std::size_t cap,
                                      const ScheduleOptions* opts = nullptr) {
    return cui_schedule_picker_ex(ui.get(), id.c_str(), cron, cap, opts);
}

inline KeymapResult keymap(ContextRef ui, zstring id, const KeymapBinding* bindings, int count,
                           const KeymapOptions* opts = nullptr) {
    return cui_keymap_ex(ui.get(), id.c_str(), bindings, count, opts);
}

inline CommitGraphResult commit_graph(ContextRef ui, zstring id, const Commit* commits, int count,
                                      const CommitGraphOptions* opts = nullptr) {
    return cui_commit_graph_ex(ui.get(), id.c_str(), commits, count, opts);
}

inline GraphResult graph_view(ContextRef ui, zstring id, const GraphNode* nodes, int node_count,
                              const GraphEdge* edges, int edge_count,
                              const GraphOptions* opts = nullptr) {
    return cui_graph_view_ex(ui.get(), id.c_str(), nodes, node_count, edges, edge_count, opts);
}

inline WaterfallResult waterfall(ContextRef ui, zstring id, const NetRequest* requests, int count,
                                 const WaterfallOptions* opts = nullptr) {
    return cui_waterfall_ex(ui.get(), id.c_str(), requests, count, opts);
}

inline TraceResult trace_view(ContextRef ui, zstring id, TraceTrack* tracks, int track_count,
                              const TraceSpan* spans, int span_count, TraceView& view,
                              int& selected, const TraceOptions* opts = nullptr) {
    return cui_trace_view_ex(ui.get(), id.c_str(), tracks, track_count, spans, span_count, &view,
                             &selected, opts);
}

inline void trace_sort(TraceSpan* spans, int count) { cui_trace_sort(spans, count); }

/* Where a span was drawn, in points (empty when it is out of view or in a folded
 * lane below its top row). `trace` is the view's id: cui_last_id right after the
 * call. Asked right after the call it answers at this frame's view in the
 * previous frame's rectangle; after end_frame, where this frame drew it. */
inline cui_rect trace_span_rect(ContextRef ui, cui_id trace, const TraceSpan& span) {
    return cui_trace_span_rect(ui.get(), trace, &span);
}

inline RegexTesterResult regex_tester(ContextRef ui, zstring id, char* pattern,
                                      std::size_t pattern_cap, char* text, std::size_t text_cap,
                                      const RegexTesterOptions* opts = nullptr) {
    return cui_regex_tester_ex(ui.get(), id.c_str(), pattern, pattern_cap, text, text_cap, opts);
}

inline TestExplorerResult test_explorer(ContextRef ui, zstring id, const TestItem* items, int count,
                                        const TestExplorerOptions* opts = nullptr) {
    return cui_test_explorer_ex(ui.get(), id.c_str(), items, count, opts);
}

inline StackTraceResult stack_trace(ContextRef ui, zstring id, const StackFrame* frames, int count,
                                    const StackTraceOptions* opts = nullptr) {
    return cui_stack_trace_ex(ui.get(), id.c_str(), frames, count, opts);
}

inline RequestBarResult request_bar(ContextRef ui, zstring id, int& method, char* url,
                                    std::size_t cap, const RequestBarOptions* opts = nullptr) {
    return cui_request_bar_ex(ui.get(), id.c_str(), &method, url, cap, opts);
}

inline void response_status(ContextRef ui, int status, double seconds, double bytes) {
    cui_response_status(ui.get(), status, seconds, bytes);
}

inline UptimeResult uptime(ContextRef ui, zstring id, const UptimeService* services, int count,
                           const UptimeOptions* opts = nullptr) {
    return cui_uptime_ex(ui.get(), id.c_str(), services, count, opts);
}

inline TimeHistogramResult time_histogram(ContextRef ui, zstring id, double start,
                                          double bucket_seconds, int buckets,
                                          const HistogramSeries* series, int series_count,
                                          double& sel_start, double& sel_end,
                                          const TimeHistogramOptions* opts = nullptr) {
    return cui_time_histogram_ex(ui.get(), id.c_str(), start, bucket_seconds, buckets, series,
                                 series_count, &sel_start, &sel_end, opts);
}

inline CoverageResult coverage(ContextRef ui, zstring id, const CoverageFile* files, int count,
                               const CoverageOptions* opts = nullptr) {
    return cui_coverage_ex(ui.get(), id.c_str(), files, count, opts);
}

inline BlameResult blame(ContextRef ui, zstring id, const char* const* lines,
                         const int* line_commit, int line_count, const BlameCommit* commits,
                         int commit_count, const BlameOptions* opts = nullptr) {
    return cui_blame_ex(ui.get(), id.c_str(), lines, line_commit, line_count, commits, commit_count,
                        opts);
}

inline FeatureFlagsResult feature_flags(ContextRef ui, zstring id, FeatureFlag* flags, int count,
                                        const char* const* envs, int env_count,
                                        const FeatureFlagsOptions* opts = nullptr) {
    return cui_feature_flags_ex(ui.get(), id.c_str(), flags, count, envs, env_count, opts);
}

inline ApiExplorerResult api_explorer(ContextRef ui, zstring id, const ApiEndpoint* endpoints,
                                      int count, const ApiExplorerOptions* opts = nullptr) {
    return cui_api_explorer_ex(ui.get(), id.c_str(), endpoints, count, opts);
}

/* ------------------------------------------------------------------------- */
/* Free helpers                                                              */
/* ------------------------------------------------------------------------- */

inline const char* accent_name(cui_accent accent) { return cui_accent_name(accent); }

inline cui_date date_today() { return cui_date_today(); }
inline int date_to_days(cui_date d) { return cui_date_to_days(d); }
inline cui_date date_from_days(int days) { return cui_date_from_days(days); }

/* Query-string parameters of a URL, up to cap pairs; returns the count. */
inline int url_params(zstring url, KvPair* pairs, int cap) {
    return cui_url_params(url.c_str(), pairs, cap);
}

/* Rewrites the query string of url from the enabled pairs. */
inline bool url_set_params(char* url, std::size_t cap, const KvPair* pairs, int count) {
    return cui_url_set_params(url, cap, pairs, count);
}

} // namespace ccui

#endif /* CCUI_COMPONENTS_H */
