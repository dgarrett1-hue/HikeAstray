/**
 ******************************************************************************
 * @file    MapBackground.hpp
 * @brief   What the map draws beneath the route and the path.
 *
 * TopoBackground shows the route's map file, and SolidBackground a plain colour.
 * Another background is another class with the same draw(): give it to
 * RouteMap::setBackground() and nothing else has to change.
 ******************************************************************************
 */

#ifndef MAP_BACKGROUND_HPP
#define MAP_BACKGROUND_HPP

#include "lvgl.h"

#include "gui/model/MapZoom.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/widgets/MapProjection.hpp"

class MapBackground
{
public:
    virtual ~MapBackground() = default;

    /// The view has changed: get what draw() will need, such as from a file.
    virtual void prepare(const MapProjection& /*projection*/, const MapZoom::Level& /*zoom*/) {}

    /// Fill @p area, in screen pixels. The screen is drawn in strips, so this
    /// is called several times a frame, each time for one strip: draw no more
    /// than the area, and keep anything slow to work out from call to call.
    virtual void draw(lv_layer_t* layer, const lv_area_t& area, const MapProjection& projection,
                      const MapZoom::Level& zoom) = 0;
};

class SolidBackground : public MapBackground
{
public:
    explicit SolidBackground(uint32_t color) : mColor(color) {}

    void draw(lv_layer_t* layer, const lv_area_t& area, const MapProjection& /*projection*/,
              const MapZoom::Level& /*zoom*/) override
    {
        lv_draw_fill_dsc_t dsc;
        lv_draw_fill_dsc_init(&dsc);
        dsc.color = Theme::rgb(mColor);
        lv_draw_fill(layer, &dsc, &area);
    }

private:
    uint32_t mColor;
};

#endif // MAP_BACKGROUND_HPP
