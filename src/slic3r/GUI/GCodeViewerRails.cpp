// The position window of the rails style: docked on the bottom band of the rails, with the details of the move.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "GCodeViewer.hpp"
#include "PreviewPanels.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "libslic3r/GCode/GCodeProcessor.hpp"
#include "libvgcode/include/PathVertex.hpp"
#include "libvgcode/include/Types.hpp"
#include "libvgcode/include/Viewer.hpp"
#include "slic3r/GUI/GUI.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/I18N.hpp"
#include "slic3r/GUI/IMSlider.hpp"
#include "slic3r/GUI/ImGuiWrapper.hpp"
#include "slic3r/GUI/LibVGCode/LibVGCodeWrapper.hpp"
#include "slic3r/GUI/MovePanelLayout.hpp"
#include "slic3r/GUI/PartPlate.hpp"
#include "slic3r/GUI/Plater.hpp"
#include "slic3r/GUI/PreviewOverlayLayout.hpp"
#include "slic3r/GUI/format.hpp"
#include "libslic3r/Color.hpp"
#include "libslic3r/Point.hpp"
#include "libvgcode/include/ColorRange.hpp"
#include <imgui.h>
#include <imgui/imgui_internal.h>

namespace Slic3r {
namespace GUI {

// Defined in GCodeViewer.cpp.
std::string to_string(libvgcode::EMoveType type);
std::string to_string(libvgcode::EGCodeExtrusionRole role);

static std::string color_scheme_value(const libvgcode::PathVertex& vertex, libvgcode::EViewType view_type, const std::string& na)
{
    const bool is_extrusion = vertex.is_extrusion();
    switch (view_type) {
    case libvgcode::EViewType::FeatureType:
        return is_extrusion ? to_string(vertex.role) : vertex.type != libvgcode::EMoveType::Noop ? to_string(vertex.type) : na;
    case libvgcode::EViewType::Height: return _u8L("Height: ") + (is_extrusion ? format("%.2f", vertex.height) : na);
    case libvgcode::EViewType::Width: return _u8L("Width: ") + (is_extrusion ? format("%.2f", vertex.width) : na);
    case libvgcode::EViewType::VolumetricFlowRate: return _u8L("Flow: ") + (is_extrusion ? format("%.2f", vertex.volumetric_rate()) : na);
    case libvgcode::EViewType::FanSpeed: return _u8L("Fan: ") + format("%.0f", vertex.fan_speed);
    case libvgcode::EViewType::Temperature: return _u8L("Temperature: ") + format("%.0f", vertex.temperature);
    case libvgcode::EViewType::LayerTimeLinear:
    case libvgcode::EViewType::LayerTimeLogarithmic: return _u8L("Layer Time: ") + format("%.1f", vertex.layer_duration);
    case libvgcode::EViewType::Tool: return _u8L("Tool: ") + std::to_string(vertex.extruder_id + 1);
    case libvgcode::EViewType::ColorPrint: return _u8L("Color: ") + std::to_string(vertex.color_id + 1);
    case libvgcode::EViewType::Acceleration: return _u8L("Acceleration: ") + format("%.0f", vertex.acceleration);
    case libvgcode::EViewType::Jerk: return _u8L("Jerk: ") + format("%.1f", vertex.jerk);
    case libvgcode::EViewType::PressureAdvance: return _u8L("PA: ") + format("%.4f", vertex.pressure_advance);
    default: return {};
    }
}

// ORCA: Length and duration of the move ending at the vertex, or a length of -1 for a move that
// does not travel. Arc moves (G2/G3) are discretized into several vertices sharing the same gcode
// line id, so the whole run is accumulated to report the arc instead of a single chord.
static std::pair<float, float> move_length_and_duration(const libvgcode::Viewer& viewer, const libvgcode::PathVertex& vertex, size_t vertex_id)
{
    const size_t time_mode = static_cast<size_t>(viewer.get_time_mode());
    if (vertex_id == 0 || !(vertex.is_extrusion() || vertex.is_travel() || vertex.is_wipe()))
        return {-1.f, vertex.times[time_mode]};

    const size_t vertices_count = viewer.get_vertices_count();
    size_t       first_id       = vertex_id;
    while (first_id > 0 && viewer.get_vertex_at(first_id - 1).gcode_id == vertex.gcode_id)
        --first_id;
    size_t last_id = vertex_id;
    while (last_id + 1 < vertices_count && viewer.get_vertex_at(last_id + 1).gcode_id == vertex.gcode_id)
        ++last_id;
    float length   = 0.f;
    float duration = 0.f;
    for (size_t i = std::max<size_t>(first_id, 1); i <= last_id; ++i) {
        const libvgcode::PathVertex& v = viewer.get_vertex_at(i);
        length += (libvgcode::convert(v.position) - libvgcode::convert(viewer.get_vertex_at(i - 1).position)).norm();
        duration += v.times[time_mode];
    }
    return {length, duration};
}

namespace {

struct MoveDetailRow
{
    std::string label;
    std::string value;
    std::string widest;
};

struct MoveDetailGroup
{
    std::string                title;
    std::vector<MoveDetailRow> rows;
    float                      label_w{0.f};
    float                      value_w{0.f};
    float                      width{0.f};
};

} // namespace

static std::vector<MoveDetailGroup> move_detail_groups(const libvgcode::PathVertex& vertex, float length, const std::string& na)
{
    const bool        is_extrusion = vertex.is_extrusion();
    const std::string mm           = _u8L("mm");
    const std::string mm_s         = _u8L("mm/s");
    auto value_or_na = [&na](bool defined, const std::string& value) { return defined ? value : na; };
    return {
        {_u8L_CONTEXT("LINE", "Move details"),
         {{_u8L("Type"), to_string(vertex.type), ""},
          // TRN Width × height of the extrusion line.
          {_u8L("W × H"), value_or_na(is_extrusion, format("%.3f × %.3f %s", vertex.width, vertex.height, mm)), "9.999 × 9.999 " + mm},
          {_u8L("Length"), value_or_na(length >= 0.f, format("%.3f %s", length, mm)), "9999.999 " + mm}}},
        {_u8L_CONTEXT("MOTION", "Move details"),
         {{_u8L("Speed"), format("%.1f %s", vertex.feedrate, mm_s), "9999.9 " + mm_s},
          {_u8L("Acceleration"), format("%.0f %s", vertex.acceleration, _u8L("mm/s²")), "99999 " + _u8L("mm/s²")},
          {_u8L("Jerk"), format("%.1f %s", vertex.jerk, mm_s), "999.9 " + mm_s}}},
        {_u8L_CONTEXT("EXTRUSION", "Move details"),
         {{_u8L("Flow rate"), value_or_na(is_extrusion, format("%.3f %s", vertex.volumetric_rate(), _u8L("mm³/s"))), "999.999 " + _u8L("mm³/s")},
          {_u8L("Pressure Advance"), format("%.4f", vertex.pressure_advance), "9.9999"}}},
        {_u8L_CONTEXT("THERMAL", "Move details"),
         {{_u8L("Temperature"), format("%.0f %s", vertex.temperature, _u8L("\u2103" /* °C */)), "999 " + _u8L("\u2103" /* °C */)},
          {_u8L("Fan speed"), format("%.0f %%", vertex.fan_speed), "100 %"}}},
    };
}

void GCodeViewer::SequentialView::Marker::render_rails_position_window(const libvgcode::Viewer* viewer, const PreviewOverlayLayout& layout,
                                                                  int move_number, int move_count, const libvgcode::EViewType& view_type)
{
    static bool properties_shown = false;
    static bool profile_shown    = false;

    m_panel_rect = CanvasUi::Rect();
    if (viewer == nullptr)
        return;

    ImGuiWrapper&     imgui  = *wxGetApp().imgui();
    const float       s      = layout.scale;
    const std::string NA_TXT = _u8L("N/A");
    const std::string mm_s   = _u8L("mm/s");

    libvgcode::PathVertex vertex    = viewer->get_current_vertex();
    size_t                vertex_id = viewer->get_current_vertex_id();
    // Seam moves may contain non-deterministic vertex data, so use the
    // last visible non-seam vertex instead (except in FeatureType view)
    if (view_type != libvgcode::EViewType::FeatureType && vertex.type == libvgcode::EMoveType::Seam) {
        const libvgcode::Interval& visible_range = viewer->get_view_visible_range();
        if (visible_range[1] > 0) {
            vertex_id = static_cast<size_t>(visible_range[1]) - 1;
            vertex    = viewer->get_vertex_at(vertex_id);
        }
    }
    const std::string detail      = color_scheme_value(vertex, view_type, NA_TXT);
    const bool        show_swatch = view_type == libvgcode::EViewType::FeatureType && vertex.type != libvgcode::EMoveType::Noop;
    const std::pair<float, float> move_extent = properties_shown ? move_length_and_duration(*viewer, vertex, vertex_id) : std::pair(-1.f, 0.f);
    const float                   length      = move_extent.first;
    const float                   duration    = move_extent.second;
    std::vector<MoveDetailGroup>  groups;
    if (properties_shown)
        groups = move_detail_groups(vertex, length, NA_TXT);

    const float text_h      = ImGui::GetTextLineHeight();
    const float item_gap    = 18.f * s;
    const float label_gap   = 12.f * s;
    const float group_gap   = 28.f * s;
    const ImVec2 padding    = ImVec2(16.f, 4.f) * s;
    const float top_inset   = 6.f * s;
    const float rule_gap    = 6.f * s;
    auto bold_width = [&imgui](const std::string& text) {
        const bool  bold  = imgui.push_bold_font();
        const float width = ImGui::CalcTextSize(text.c_str()).x;
        if (bold)
            imgui.pop_bold_font();
        return width;
    };
    for (MoveDetailGroup& g : groups) {
        for (const MoveDetailRow& r : g.rows) {
            g.label_w = std::max(g.label_w, ImGui::CalcTextSize(r.label.c_str()).x);
            g.value_w = std::max({g.value_w, ImGui::CalcTextSize(r.value.c_str()).x, ImGui::CalcTextSize(r.widest.c_str()).x});
        }
        g.width = std::max(bold_width(g.title), g.label_w + label_gap + g.value_w);
    }

    static constexpr const char* MOVE_MARK = "\x1f";
    const std::string move_text    = format(_u8L("Move %1% of %2%"), MOVE_MARK, move_count);
    const size_t      move_split   = move_text.find(MOVE_MARK);
    const std::string move_prefix  = move_text.substr(0, move_split);
    const std::string move_suffix  = move_split == std::string::npos ? "" : move_text.substr(move_split + std::strlen(MOVE_MARK));
    const std::string time_label   = _u8L("Time");
    const std::string time_value   = get_time_dhms(viewer->get_estimated_time_at(vertex_id));
    const std::string speed_label  = _u8L("Speed");
    const std::string speed_value  = format("%.0f %s", vertex.feedrate, mm_s);
    const std::string profile_btn  = _u8L("Speed profile");
    const bool        show_filament  = viewer->get_used_extruders_count() > 1;
    const std::string filament_label = _u8L("Filament");
    const std::string filament_value = std::to_string(vertex.extruder_id + 1);

    const Vec3d     plate_origin = wxGetApp().plater()->get_partplate_list().get_curr_plate()->get_origin();
    libvgcode::AABox extent      = viewer->get_bounding_box();
    for (libvgcode::Vec3& corner : extent) {
        corner[0] -= static_cast<float>(plate_origin.x());
        corner[1] -= static_cast<float>(plate_origin.y());
    }
    const float extent_max = std::max({std::abs(extent[0][0]), std::abs(extent[1][0]), std::abs(extent[0][1]), std::abs(extent[1][1]),
                                       std::abs(extent[0][2]), std::abs(extent[1][2])});
    const char* precision  = m_high_precision_gcode ? (extent_max > 9999 ? "%.2f" : extent_max > 999 ? "%.3f" : "%.4f")
                                                    : (extent_max > 9999 ? "%.1f" : extent_max > 999 ? "%.2f" : "%.3f");
    const float max_speed  = viewer->get_color_range(libvgcode::EViewType::Speed).get_range()[1];

    auto text_width = [](const std::string& text) { return ImGui::CalcTextSize(text.c_str()).x; };

    const float space         = text_width(" ");
    const float chevron_w     = 16.f * s + 4.f * s;
    const float swatch_w      = show_swatch ? text_h * 0.7f + space : 0.f;
    float       detail_w      = text_width(detail);
    if (view_type == libvgcode::EViewType::FeatureType)
        for (size_t r = 0; r < libvgcode::GCODE_EXTRUSION_ROLES_COUNT; ++r)
            detail_w = std::max(detail_w, text_width(to_string(libvgcode::EGCodeExtrusionRole(r))));
    const float move_num_w    = std::max(bold_width(std::to_string(move_count)), bold_width(std::to_string(move_number)));
    const float move_w        = text_width(move_prefix) + move_num_w + text_width(move_suffix);
    const float time_value_w  = std::max(text_width(get_time_dhms(viewer->get_estimated_time())), text_width(time_value));
    const float time_w        = text_width(time_label) + space + time_value_w;
    std::array<float, 3> axis_value_w;
    for (size_t i = 0; i < 3; ++i)
        axis_value_w[i] = std::max(text_width(format(precision, extent[0][i])), text_width(format(precision, extent[1][i])));
    const float axis_label_w  = text_width("X ");
    const float position_w    = 3.f * axis_label_w + axis_value_w[0] + axis_value_w[1] + axis_value_w[2] + 4.f * space;
    const float speed_value_w = std::max(text_width(format("%.0f %s", max_speed > 0.f && max_speed < 1e6f ? max_speed : vertex.feedrate, mm_s)), text_width(speed_value));
    const float speed_w       = text_width(speed_label) + space + speed_value_w;
    float       filament_num_w = 0.f;
    for (const uint8_t id : viewer->get_used_extruders_ids())
        filament_num_w = std::max(filament_num_w, text_width(std::to_string(id + 1)));
    const float dot_d         = text_h * 0.7f;
    const float filament_w    = show_filament ? text_width(filament_label) + 2.f * space + dot_d + filament_num_w : 0.f;
    const float profile_btn_w = text_width(profile_btn) + 16.f * s;
    // TRN Title of the speed chart of a move: its length in millimeters and its duration in seconds.
    const std::string profile_title_fmt = _u8L("Actual speed profile · %1% mm · %2% s");
    const std::string profile_title     = format(profile_title_fmt, format("%.3f", std::max(length, 0.f)), format("%.3f", duration));
    const std::string no_profile    = _u8L("No speed profile for this move");
    const float profile_w     = std::max({240.f * s, text_width(format(profile_title_fmt, "9999.999", "999.999")), text_width(no_profile)});
    const float more_w        = text_width(format(_L_PLURAL("%1% more", "%1% more", 4), 4)) + 16.f * s;

    MovePanelWidths widths;
    widths.available      = layout.panel_width(FLT_MAX) - 2.f * padding.x;
    widths.fixed          = chevron_w + move_w + item_gap + speed_w + item_gap + swatch_w + detail_w + (show_filament ? item_gap + filament_w : 0.f);
    widths.time           = properties_shown ? time_w : 0.f;
    widths.position       = position_w;
    widths.spacing        = item_gap;
    widths.group_spacing  = group_gap;
    widths.profile_button = properties_shown ? profile_btn_w : 0.f;
    widths.profile_chart  = properties_shown ? profile_w : 0.f;
    widths.more_button    = more_w;
    if (properties_shown)
        for (const MoveDetailGroup& g : groups)
            widths.groups.push_back(g.width);
    const MovePanelVisibility visible             = fit_move_panel(widths);
    const bool                show_profile_button = properties_shown && visible.show_profile;
    const bool                show_chart          = show_profile_button && profile_shown;

    const bool show_time = properties_shown && visible.show_time;
    float row_w = widths.fixed + (show_time ? item_gap + time_w : 0.f) + (visible.show_position ? item_gap + position_w : 0.f);
    if (show_profile_button)
        row_w += item_gap + profile_btn_w;
    float body_w = 0.f;
    if (properties_shown) {
        for (size_t i = 0; i < visible.visible_groups; ++i)
            body_w += (i > 0 ? group_gap : 0.f) + groups[i].width;
        if (show_chart)
            body_w += group_gap + profile_w;
        if (visible.visible_groups < groups.size())
            body_w += group_gap + more_w;
    }
    const float panel_w = layout.panel_width(std::ceil(std::max(row_w, body_w) + 2.f * padding.x));
    const float panel_x = layout.panel_left(panel_w);

    imgui.set_next_window_pos(panel_x, layout.band_bottom, ImGuiCond_Always, 0.f, 1.f);
    ImGui::SetNextWindowSizeConstraints(ImVec2(panel_w, 0.f), ImVec2(panel_w, FLT_MAX));
    ImVec4 background = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    background.w      = 0.8f;
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(item_gap, 4.f * s));
    imgui.begin(std::string("ToolPosition"), ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
                                                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);

    const ImVec4 text_color = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    const ImVec4 muted      = ImVec4(text_color.x, text_color.y, text_color.z, 0.6f);
    auto slot = [&](float width, auto&& draw) {
        const float x = ImGui::GetCursorPosX();
        draw();
        ImGui::SameLine(x + width + item_gap);
    };
    auto right_aligned = [](float slot_w, float text_w, auto&& draw) {
        ImGui::SameLine(0.f, 0.f);
        ImGui::Dummy(ImVec2(std::max(0.f, slot_w - text_w), 0.f));
        ImGui::SameLine(0.f, 0.f);
        draw();
    };
    const bool profile_available = vertex.is_extrusion() || vertex.is_travel() || vertex.is_wipe();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + top_inset);

    auto draw_group = [&](const MoveDetailGroup& g) {
        ImGui::BeginGroup();
        const bool bold = imgui.push_bold_font();
        ImGui::TextColored(muted, "%s", g.title.c_str());
        if (bold)
            imgui.pop_bold_font();
        for (const MoveDetailRow& r : g.rows) {
            ImGui::TextColored(muted, "%s", r.label.c_str());
            ImGui::SameLine(0.f, std::max(0.f, g.width - text_width(r.label) - text_width(r.value)));
            ImGuiWrapper::text(r.value);
        }
        ImGui::EndGroup();
    };

    if (properties_shown) {
        bool first = true;
        auto next  = [&] {
            if (!first)
                ImGui::SameLine(0.f, group_gap);
            first = false;
        };
        for (size_t i = 0; i < visible.visible_groups; ++i) {
            next();
            draw_group(groups[i]);
            if (i == 1 && show_chart) {
                next();
                ImGui::BeginGroup();
                const ImVec2 chart_size(profile_w, 3.f * text_h + 2.f * 4.f * s);
                if (profile_available) {
                    ImGui::TextColored(muted, "%s", profile_title.c_str());
#if ENABLE_ACTUAL_SPEED_DEBUG
                    m_actual_speed_imgui_widget.plot(chart_size, s);
#endif // ENABLE_ACTUAL_SPEED_DEBUG
                } else {
                    ImGui::TextColored(muted, "%s", profile_btn.c_str());
                    const ImVec2 p = ImGui::GetCursorScreenPos();
                    ImGui::Dummy(chart_size);
                    const ImVec2 text = ImGui::CalcTextSize(no_profile.c_str());
                    ImGui::GetWindowDrawList()->AddText(p + ImVec2(0.5f * (chart_size.x - text.x), 0.5f * (chart_size.y - text.y)),
                                                        ImGui::GetColorU32(muted), no_profile.c_str());
                }
                ImGui::EndGroup();
            }
        }
        const size_t hidden = groups.size() - visible.visible_groups;
        if (hidden > 0) {
            next();
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.f * s);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
            ImGui::PushStyleColor(ImGuiCol_Border, muted);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + text_h);
            if (ImGui::Button(format(_L_PLURAL("%1% more", "%1% more", hidden), hidden).c_str(), ImVec2(more_w, 0.f)))
                ImGui::OpenPopup("##more_move_details");
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar(2);

            ImGui::SetNextWindowPos(ImVec2(ImGui::GetItemRectMin().x, ImGui::GetWindowPos().y - layout.gap), ImGuiCond_Always, ImVec2(0.f, 1.f));
            if (ImGui::BeginPopup("##more_move_details")) {
                for (size_t i = visible.visible_groups; i < groups.size(); ++i) {
                    if (i > visible.visible_groups)
                        ImGui::SameLine(0.f, group_gap);
                    draw_group(groups[i]);
                }
                ImGui::EndPopup();
            }
        }
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + rule_gap);
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(text_color.x, text_color.y, text_color.z, 0.2f));
        ImGui::Separator();
        ImGui::PopStyleColor();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + rule_gap);
    }

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.f * s);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.f, 2.f) * s);
    ImGui::PushStyleColor(ImGuiCol_Button, properties_shown ? ImVec4(text_color.x, text_color.y, text_color.z, 0.15f) : ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive));
    const float row_y = ImGui::GetCursorPosY();
    if (imgui.glyph_button(properties_shown ? ImGui::UnfoldButtonIcon : ImGui::FoldButtonIcon, ImVec2(16.f, 16.f) * s)) {
        properties_shown = !properties_shown;
        imgui.set_requires_extra_frame();
    }
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(2);
    ImGui::SameLine(padding.x + chevron_w + 4.f * s);

    slot(move_w, [&] {
        ImGui::TextColored(muted, "%s", move_prefix.c_str());
        right_aligned(move_num_w, bold_width(std::to_string(move_number)), [&] {
            const bool bold = imgui.push_bold_font();
            ImGuiWrapper::text(std::to_string(move_number));
            if (bold)
                imgui.pop_bold_font();
        });
        ImGui::SameLine(0.f, 0.f);
        ImGui::TextColored(muted, "%s", move_suffix.c_str());
    });
    if (show_time)
        slot(time_w, [&] {
            ImGui::TextColored(muted, "%s", time_label.c_str());
            right_aligned(space + time_value_w, text_width(time_value), [&] { ImGuiWrapper::text(time_value); });
        });
    if (visible.show_position) {
        auto pos = vertex.position;
        pos[0] -= static_cast<float>(plate_origin.x());
        pos[1] -= static_cast<float>(plate_origin.y());
        slot(position_w, [&] {
            const std::array<std::pair<const char*, ColorRGBA>, 3> axes = {{{"X ", ColorRGBA::X()}, {"Y ", ColorRGBA::Y()}, {"Z ", ColorRGBA::Z()}}};
            for (size_t i = 0; i < 3; ++i) {
                if (i > 0)
                    ImGui::SameLine(0.f, 2.f * space);
                ImGui::TextColored(ImGuiWrapper::to_ImVec4(axes[i].second), "%s", axes[i].first);
                const std::string value = format(precision, pos[i]);
                right_aligned(axis_value_w[i], text_width(value), [&] { ImGuiWrapper::text(value); });
            }
        });
    }
    slot(speed_w, [&] {
        ImGui::TextColored(muted, "%s", speed_label.c_str());
        right_aligned(space + speed_value_w, text_width(speed_value), [&] { ImGuiWrapper::text(speed_value); });
    });
    if (show_filament)
        slot(filament_w, [&] {
            ImGui::TextColored(muted, "%s", filament_label.c_str());
            ImGui::SameLine(0.f, space);
            const libvgcode::PaletteWithAlpha& tools = viewer->get_tool_colors();
            ColorRGBA color = vertex.extruder_id < tools.size() ? libvgcode::convert(tools[vertex.extruder_id]) : ColorRGBA::GRAY();
            color.a(1.f);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddCircleFilled(p + ImVec2(0.5f * dot_d, 0.5f * text_h), 0.5f * dot_d, ImGuiWrapper::to_ImU32(color), 16);
            ImGui::Dummy(ImVec2(dot_d, text_h));
            right_aligned(space + filament_num_w, text_width(filament_value), [&] { ImGuiWrapper::text(filament_value); });
        });
    if (show_swatch) {
        const ImVec2 p  = ImGui::GetCursorScreenPos();
        const float  sw = text_h * 0.7f;
        const ColorRGBA c = libvgcode::convert(viewer->get_vertex_color(vertex));
        ImGui::GetWindowDrawList()->AddRectFilled(p + ImVec2(0.f, 0.5f * (text_h - sw)), p + ImVec2(sw, 0.5f * (text_h + sw)),
                                                  ImGuiWrapper::to_ImU32(c), 2.f * s);
        ImGui::Dummy(ImVec2(sw, text_h));
        ImGui::SameLine(0.f, space);
    }
    ImGuiWrapper::text(detail);

    if (show_profile_button) {
        const float btn_x = ImGui::GetWindowContentRegionMax().x - profile_btn_w;
        ImGui::SameLine(std::max(btn_x, ImGui::GetCursorPosX()));
        ImGui::SetCursorPosY(row_y);
        const bool active = profile_shown;
        if (active)
            imgui.push_confirm_button_style();
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.f * s);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, active ? 0.f : 1.f);
        ImGui::PushStyleColor(ImGuiCol_Border, muted);
        if (!active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
        }
        if (imgui.button(from_u8(profile_btn), ImVec2(profile_btn_w, 0.f), true)) {
            profile_shown = !profile_shown;
            imgui.set_requires_extra_frame();
        }
        if (!active)
            ImGui::PopStyleColor(2);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
        if (active)
            imgui.pop_confirm_button_style();
    }

    const ImVec2 wnd_pos  = ImGui::GetWindowPos();
    const ImVec2 wnd_size = ImGui::GetWindowSize();
    m_panel_rect          = {wnd_pos.x, wnd_pos.y, wnd_pos.x + wnd_size.x, wnd_pos.y + wnd_size.y};
    ImGui::GetBackgroundDrawList()->AddRectFilled(wnd_pos, ImVec2(wnd_pos.x + wnd_size.x, layout.band_bottom), ImGui::GetColorU32(background),
                                                  10.f * s, ImDrawFlags_RoundCornersTop);
    const float fillet = 10.f * s;
    const float right  = wnd_pos.x + wnd_size.x;
    if (layout.bottom_band.left < wnd_pos.x - fillet)
        draw_concave_corner(ImGui::GetBackgroundDrawList(), ImVec2(wnd_pos.x, layout.band_bottom), -1.f, -1.f, fillet, ImGui::GetColorU32(background));
    if (layout.bottom_band.right > right + fillet)
        draw_concave_corner(ImGui::GetBackgroundDrawList(), ImVec2(right, layout.band_bottom), 1.f, -1.f, fillet, ImGui::GetColorU32(background));
    imgui.end();
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(2);
}

} // namespace GUI
} // namespace Slic3r
