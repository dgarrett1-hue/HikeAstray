/**
 ******************************************************************************
 * @file    RouteMap.hpp
 * @brief   The map: background, route (blue), path hiked (green), the hiker
 *          and a scale bar, with the direction of travel up.
 ******************************************************************************
 */

#ifndef ROUTE_MAP_HPP
#define ROUTE_MAP_HPP

#include "lvgl.h"

#include "MapView.hpp"
#include "gui/model/MapZoom.hpp"
#include "gui/widgets/MapBackground.hpp"
#include "gui/widgets/MapProjection.hpp"
#include "gui/widgets/TopoBackground.hpp"

namespace Widgets
{

class RouteMap
{
public:
    /// Fills @p parent, a full-screen container. Shows @p file, which must
    /// outlive the map, under the route.
    RouteMap(lv_obj_t* parent, MapFile& file);

    /// Draw @p view, which must stay in place until the next call.
    void show(const MapView& view, const MapZoom::Level& zoom, bool imperial);

    /// Use another background, which must outlive the map.
    void setBackground(MapBackground& background);

private:
    static void drawCb(lv_event_t* e);
    void draw(lv_layer_t* layer) const;
    void drawLines(lv_layer_t* layer, const MapLines& lines, uint32_t color, int32_t width) const;
    void drawHiker(lv_layer_t* layer) const;

    TopoBackground        mTopo;
    MapBackground*        mBackground;
    const MapView*        mView = nullptr;
    const MapZoom::Level* mZoom = &MapZoom::kLevels[MapZoom::kDefault];
    MapProjection         mProjection;
    lv_obj_t*             mCanvas    = nullptr;
    lv_obj_t*             mScaleBar  = nullptr;
    lv_obj_t*             mScaleText = nullptr;
};

} // namespace Widgets

#endif // ROUTE_MAP_HPP
