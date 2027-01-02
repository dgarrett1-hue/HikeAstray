/**
 ******************************************************************************
 * @file    TopoBackground.hpp
 * @brief   The route's map file as the map's background; a plain colour where
 *          there is none.
 ******************************************************************************
 */

#ifndef TOPO_BACKGROUND_HPP
#define TOPO_BACKGROUND_HPP

#include "gui/model/MapFile.hpp"
#include "gui/widgets/MapBackground.hpp"
#include "gui/widgets/MapPainter.hpp"

class TopoBackground : public SolidBackground
{
public:
    /// @p file must outlive the background.
    TopoBackground(MapFile& file, uint32_t color) : SolidBackground(color), mFile(file) {}

    void prepare(const MapProjection& projection, const MapZoom::Level& zoom) override;
    void draw(lv_layer_t* layer, const lv_area_t& area, const MapProjection& projection,
              const MapZoom::Level& zoom) override;

private:
    MapFile&   mFile;
    MapPainter mPainter;
    bool       mReady = false;
};

#endif // TOPO_BACKGROUND_HPP
