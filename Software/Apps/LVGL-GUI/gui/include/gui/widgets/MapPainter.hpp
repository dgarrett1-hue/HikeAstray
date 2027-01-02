/**
 ******************************************************************************
 * @file    MapPainter.hpp
 * @brief   Paints a map file's ground, water, roads and trails into pixels.
 *
 * It writes the pixels itself: a wide view has a thousand pieces of line, far
 * too many to hand to LVGL one by one. Nothing is smoothed, as the panel has
 * only four levels to a channel.
 *
 * The colours and widths are also in HikeAstray-Maps (hikemap/preview.py).
 ******************************************************************************
 */

#ifndef MAP_PAINTER_HPP
#define MAP_PAINTER_HPP

#include <cstdint>

#include "gui/model/MapFile.hpp"
#include "gui/model/MapZoom.hpp"
#include "gui/widgets/MapProjection.hpp"

class MapPainter
{
public:
    /// RGB565 pixels of the screen from (x1, y1) to (x2, y2), both included.
    struct Target {
        uint16_t* pixels;
        int32_t   stride;            ///< Pixels from one row to the next
        int32_t   x1, y1, x2, y2;
    };

    /// Get ready to paint a view of the map. The tiles must stay in place.
    void setView(const MapFile::View& view, const MapFile& file, const MapProjection& projection, uint8_t zoom);

    /// Paint the part of the view in @p target. Where the map has no tiles the
    /// pixels are left as they are.
    void paint(const Target& target) const;

private:
    void paintGround(const Target& target) const;
    void paintLines(const Target& target, uint8_t kind, uint16_t color, int32_t width) const;

    const MapFile::View* mView = nullptr;
    uint8_t  mZoom = 0;
    uint16_t mColors[256] {};           ///< For each height
    // From the screen to the block of tiles: tiles east and north of its corner.
    float mEast0 = 0, mEastX = 0, mEastY = 0;
    float mNorth0 = 0, mNorthX = 0, mNorthY = 0;
    // And back.
    float mX0 = 0, mXEast = 0, mXNorth = 0;
    float mY0 = 0, mYEast = 0, mYNorth = 0;
};

#endif // MAP_PAINTER_HPP
