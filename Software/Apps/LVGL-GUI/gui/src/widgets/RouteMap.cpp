/**
 ******************************************************************************
 * @file    RouteMap.cpp
 * @brief   The map (see RouteMap.hpp).
 ******************************************************************************
 */

#include "gui/widgets/RouteMap.hpp"

#include <algorithm>

#include "SDK/Utils/Utils.hpp"

using namespace SDK::GUI;

namespace
{
// Pale, so that both dark lines stand out, in sunlight too.
constexpr uint32_t kBackground = Color::CREAM;
constexpr uint32_t kRouteColor = Color::BLUE;
constexpr uint32_t kPathColor  = Color::GREEN_MID;
// The path is narrower: where the hiker follows the route, blue shows beside it.
constexpr int32_t kRouteWidth = 8;
constexpr int32_t kPathWidth  = 4;

constexpr int32_t kScaleY = 212;
constexpr int32_t kScaleW = 84;

bool overlaps(const lv_area_t& a, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    return x1 <= a.x2 && x2 >= a.x1 && y1 <= a.y2 && y2 >= a.y1;
}

lv_point_precise_t precise(const MapProjection::Pixel& p)
{
    return { static_cast<lv_value_precise_t>(lroundf(p.x)), static_cast<lv_value_precise_t>(lroundf(p.y)) };
}
} // namespace

namespace Widgets
{

RouteMap::RouteMap(lv_obj_t* parent, MapFile& file)
    : mTopo(file, kBackground)
    , mBackground(&mTopo)
{
    mCanvas = Theme::container(parent, 0, 0, 240, 240);
    lv_obj_add_event_cb(mCanvas, &RouteMap::drawCb, LV_EVENT_DRAW_MAIN, this);

    // On black, to stay readable over the lines and any background.
    Theme::box(parent, 120 - kScaleW / 2, kScaleY - 26, kScaleW, 34, Color::BLACK, 12);
    mScaleText = Theme::label(parent, Theme::Font::Medium18, "", 120 - kScaleW / 2, kScaleY - 25, kScaleW);
    mScaleBar  = Theme::box(parent, 0, kScaleY, 1, 3, Color::WHITE, 0);
}

void RouteMap::setBackground(MapBackground& background)
{
    mBackground = &background;
    lv_obj_invalidate(mCanvas);
}

void RouteMap::show(const MapView& view, const MapZoom::Level& zoom, bool imperial)
{
    mView       = &view;
    mZoom       = &zoom;
    mProjection = MapProjection(view.centre, zoom.radiusM, view.headingKnown ? view.headingRad : 0.0f);
    if (view.valid) {
        mBackground->prepare(mProjection, zoom);
    }

    const float   metres = imperial ? SDK::Utils::feetToMeters(zoom.scaleFt) : zoom.scaleM;
    const int32_t width  = lroundf(metres / mProjection.metresPerPixel);
    lv_obj_set_width(mScaleBar, width);
    lv_obj_set_x(mScaleBar, 120 - width / 2);
    lv_label_set_text(mScaleText, imperial ? zoom.scaleTextFt : zoom.scaleText);
    lv_obj_invalidate(mCanvas);
}

void RouteMap::drawCb(lv_event_t* e)
{
    static_cast<const RouteMap*>(lv_event_get_user_data(e))->draw(lv_event_get_layer(e));
}

void RouteMap::draw(lv_layer_t* layer) const
{
    const lv_area_t& clip = layer->_clip_area;
    const lv_area_t  area = { std::max<int32_t>(clip.x1, 0), std::max<int32_t>(clip.y1, 0),
                              std::min<int32_t>(clip.x2, 239), std::min<int32_t>(clip.y2, 239) };
    if (area.x1 > area.x2 || area.y1 > area.y2) {
        return;
    }
    mBackground->draw(layer, area, mProjection, *mZoom);

    if (mView && mView->valid) {
        drawLines(layer, mView->route, kRouteColor, kRouteWidth);
        drawLines(layer, mView->path, kPathColor, kPathWidth);
        drawHiker(layer);
    }

    // The rim, for the button hints and the page indicator.
    lv_draw_arc_dsc_t rim;
    lv_draw_arc_dsc_init(&rim);
    rim.color       = Theme::rgb(Color::BLACK);
    rim.center      = { 120, 120 };
    rim.radius      = 122;
    rim.width       = 122 - static_cast<int32_t>(MapProjection::kRadiusPx);
    rim.start_angle = 0;
    rim.end_angle   = 360;
    lv_draw_arc(layer, &rim);
}

void RouteMap::drawLines(lv_layer_t* layer, const MapLines& lines, uint32_t color, int32_t width) const
{
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.color       = Theme::rgb(color);
    dsc.width       = width;
    dsc.round_start = 1;
    dsc.round_end   = 1;

    const float unit = mView->radiusM / MapLines::kUnits;
    lv_point_precise_t previous {};
    for (uint16_t i = 0; i < lines.count; ++i) {
        const MapLines::Point& p = lines.points[i];
        const lv_point_precise_t at = precise(mProjection.toScreen({ p.east * unit, p.north * unit }));
        // Only what reaches into the strip being drawn.
        if (!p.startsLine &&
            overlaps(layer->_clip_area,
                     static_cast<int32_t>(std::min(previous.x, at.x)) - width, static_cast<int32_t>(std::min(previous.y, at.y)) - width,
                     static_cast<int32_t>(std::max(previous.x, at.x)) + width, static_cast<int32_t>(std::max(previous.y, at.y)) + width)) {
            dsc.p1 = previous;
            dsc.p2 = at;
            lv_draw_line(layer, &dsc);
        }
        previous = at;
    }
}

void RouteMap::drawHiker(lv_layer_t* layer) const
{
    if (!overlaps(layer->_clip_area, 104, 104, 136, 136)) {
        return;
    }
    if (!mView->headingKnown) {
        // No direction yet: a dot, with north up.
        const lv_area_t dot = { 112, 112, 128, 128 };
        lv_draw_rect_dsc_t dsc;
        lv_draw_rect_dsc_init(&dsc);
        dsc.radius       = LV_RADIUS_CIRCLE;
        dsc.bg_color     = Theme::rgb(Color::RED);
        dsc.border_color = Theme::rgb(Color::BLACK);
        dsc.border_width = 2;
        lv_draw_rect(layer, &dsc, &dot);
        return;
    }
    lv_draw_triangle_dsc_t dsc;
    lv_draw_triangle_dsc_init(&dsc);
    dsc.color = Theme::rgb(Color::BLACK);
    dsc.p[0]  = { 120, 104 };
    dsc.p[1]  = { 107, 134 };
    dsc.p[2]  = { 133, 134 };
    lv_draw_triangle(layer, &dsc);
    dsc.color = Theme::rgb(Color::RED);
    dsc.p[0]  = { 120, 109 };
    dsc.p[1]  = { 110, 132 };
    dsc.p[2]  = { 130, 132 };
    lv_draw_triangle(layer, &dsc);
}

} // namespace Widgets
