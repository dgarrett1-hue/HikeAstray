/**
 ******************************************************************************
 * @file    MapPainter.cpp
 * @brief   Paints the map (see MapPainter.hpp).
 ******************************************************************************
 */

#include "gui/widgets/MapPainter.hpp"

#include <algorithm>
#include <cmath>

#include "SDK/GUI/Color.hpp"

using namespace SDK::GUI;

namespace
{

constexpr uint16_t rgb565(uint32_t c)
{
    return static_cast<uint16_t>((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F));
}

// Low to high. Pale, for the route and the path to stand out.
constexpr uint16_t kBands[] = { rgb565(Color::SAGE),  rgb565(Color::CREAM), rgb565(Color::LEMON),
                                rgb565(Color::BROWN), rgb565(Color::ROSE),  rgb565(Color::WHITE) };
constexpr uint8_t  kBandCount = sizeof(kBands) / sizeof(kBands[0]);
constexpr uint16_t kWater = rgb565(Color::CYAN_LIGHT);

struct Style {
    uint16_t color;
    uint8_t  width[MapZoom::kCount];   ///< Pixels at each zoom level
};
// By the kind of line less 1, in drawing order.
constexpr Style kStyles[] = {
    { rgb565(Color::SKY),         { 3, 2, 1, 1, 1, 1, 1 } },   // shore
    { rgb565(Color::SKY),         { 3, 3, 2, 2, 1, 1, 1 } },   // stream
    { rgb565(Color::SKY),         { 6, 5, 4, 3, 3, 2, 2 } },   // river
    { rgb565(Color::GRAY),        { 7, 5, 3, 2, 2, 1, 1 } },   // minor road
    { rgb565(Color::GRAY_DARK),   { 9, 7, 5, 4, 3, 2, 1 } },   // major road
    { rgb565(Color::SIENNA_DARK), { 5, 4, 3, 2, 2, 1, 1 } },   // track
    { rgb565(Color::SIENNA_DARK), { 4, 3, 2, 2, 2, 1, 1 } },   // path
};

constexpr float kFixed = 65536.0f;

int32_t floorInt(float v)
{
    const auto i = static_cast<int32_t>(v);
    return i - (v < static_cast<float>(i) ? 1 : 0);
}

int32_t ceilInt(float v) { return -floorInt(-v); }

/// A line @p width pixels wide: a run of pixels across it for each step along
/// its longer axis. A pixel belongs to it if its middle does.
void paintLine(const MapPainter::Target& t, float x1, float y1, float x2, float y2, uint16_t color, int32_t width)
{
    const bool steep = fabsf(y2 - y1) > fabsf(x2 - x1);
    if (steep) {
        std::swap(x1, y1);
        std::swap(x2, y2);
    }
    if (x1 > x2) {
        std::swap(x1, x2);
        std::swap(y1, y2);
    }
    // From here x is along and y across.
    const int32_t alongMin  = steep ? t.y1 : t.x1;
    const int32_t alongMax  = steep ? t.y2 : t.x2;
    const int32_t acrossMin = steep ? t.x1 : t.y1;
    const int32_t acrossMax = steep ? t.x2 : t.y2;
    const int32_t alongStep  = steep ? t.stride : 1;
    const int32_t acrossStep = steep ? 1 : t.stride;

    const float length = x2 - x1;
    const float slope  = length > 0.0f ? (y2 - y1) / length : 0.0f;
    const float half   = 0.5f * static_cast<float>(width) * (width > 1 ? sqrtf(1.0f + slope * slope) : 1.0f);

    const int32_t from = std::max(alongMin, floorInt(x1));
    const int32_t to   = std::min(alongMax, floorInt(x2));
    for (int32_t a = from; a <= to; ++a) {
        const float middle = std::min(std::max(static_cast<float>(a) + 0.5f, x1), x2);
        const float y = y1 + (middle - x1) * slope;
        int32_t low  = ceilInt(y - half - 0.5f);
        int32_t high = ceilInt(y + half - 0.5f) - 1;
        low  = std::max(low, acrossMin);
        high = std::min(high, acrossMax);
        uint16_t* p = t.pixels + (a - alongMin) * alongStep + (low - acrossMin) * acrossStep;
        for (int32_t b = low; b <= high; ++b, p += acrossStep) {
            *p = color;
        }
    }
}

/// Fills the notch where two pieces of a wide line meet.
void paintJoint(const MapPainter::Target& t, float x, float y, uint16_t color, int32_t width)
{
    const float half = 0.5f * static_cast<float>(width);
    const int32_t top    = std::max(t.y1, ceilInt(y - half - 0.5f));
    const int32_t bottom = std::min(t.y2, floorInt(y + half - 0.5f));
    for (int32_t row = top; row <= bottom; ++row) {
        const float dy    = static_cast<float>(row) + 0.5f - y;
        const float reach = sqrtf(std::max(0.0f, half * half - dy * dy));
        const int32_t left  = std::max(t.x1, ceilInt(x - reach - 0.5f));
        const int32_t right = std::min(t.x2, floorInt(x + reach - 0.5f));
        uint16_t* p = t.pixels + (row - t.y1) * t.stride + (left - t.x1);
        for (int32_t col = left; col <= right; ++col) {
            *p++ = color;
        }
    }
}

} // namespace

void MapPainter::setView(const MapFile::View& view, const MapFile& file, const MapProjection& projection, uint8_t zoom)
{
    mView = &view;
    mZoom = std::min<uint8_t>(zoom, MapZoom::kCount - 1);

    uint8_t band = 0;
    for (int h = 0; h < 256; ++h) {
        while (band < file.bandCount() && h >= file.bands()[band]) {
            ++band;
        }
        mColors[h] = kBands[std::min<uint8_t>(band, kBandCount - 1)];
    }

    // Where the hiker is in the block, and the size of a tile in metres. The
    // plane is the one the route is drawn on, so that the two agree.
    const Geo::Plane plane(projection.centre);
    const Geo::Plane::Vec corner = plane.toPlane(view.corner);
    const Geo::Plane::Vec next   = plane.toPlane(
        { static_cast<int32_t>(static_cast<uint32_t>(view.corner.lat) + view.tileLat),
          static_cast<int32_t>(static_cast<uint32_t>(view.corner.lon) + view.tileLon) });
    const float tileX = next.x - corner.x;
    const float tileY = next.y - corner.y;

    const float mpp = projection.metresPerPixel;
    const float c   = MapProjection::kCentrePx;
    mEastX  = projection.cosH * mpp / tileX;
    mEastY  = -projection.sinH * mpp / tileX;
    mNorthX = -projection.sinH * mpp / tileY;
    mNorthY = -projection.cosH * mpp / tileY;
    mEast0  = -corner.x / tileX - c * (mEastX + mEastY);
    mNorth0 = -corner.y / tileY - c * (mNorthX + mNorthY);

    const MapProjection::Pixel origin = projection.toScreen(corner);
    mX0     = origin.x;
    mY0     = origin.y;
    mXEast  = tileX * projection.cosH / mpp;
    mXNorth = -tileY * projection.sinH / mpp;
    mYEast  = -tileX * projection.sinH / mpp;
    mYNorth = -tileY * projection.cosH / mpp;
}

void MapPainter::paint(const Target& target) const
{
    if (!mView) {
        return;
    }
    paintGround(target);
    uint8_t kind = 0;
    for (const Style& style : kStyles) {
        paintLines(target, ++kind, style.color, style.width[mZoom]);
    }
}

void MapPainter::paintGround(const Target& target) const
{
    // Positions are in elevation cells, in 16.16 fixed point: the tile is in the
    // bits above 22, the cell in the 6 below and the place in the cell in the rest.
    constexpr float kScale = MapFile::kCells * kFixed;
    static_assert(MapFile::kCells == 64 && MapFile::kMask == 128, "The shifts below are for these");
    const auto stepEast  = static_cast<int32_t>(lroundf(mEastX * kScale));
    const auto stepNorth = static_cast<int32_t>(lroundf(mNorthX * kScale));

    for (int32_t y = target.y1; y <= target.y2; ++y) {
        // Only the round map: the rim covers the rest.
        const float dy = static_cast<float>(y) + 0.5f - MapProjection::kCentrePx;
        const float r  = MapProjection::kRadiusPx + 1.0f;
        if (dy * dy >= r * r) {
            continue;
        }
        const float   reach = sqrtf(r * r - dy * dy);
        const int32_t x1 = std::max(target.x1, floorInt(MapProjection::kCentrePx - reach));
        const int32_t x2 = std::min(target.x2, ceilInt(MapProjection::kCentrePx + reach));
        if (x1 > x2) {
            continue;
        }
        const float px = static_cast<float>(x1) + 0.5f;
        const float py = static_cast<float>(y) + 0.5f;
        auto east  = static_cast<int32_t>((mEast0 + px * mEastX + py * mEastY) * kScale);
        auto north = static_cast<int32_t>((mNorth0 + px * mNorthX + py * mNorthY) * kScale);
        uint16_t* out = target.pixels + (y - target.y1) * target.stride + (x1 - target.x1);

        for (int32_t x = x1; x <= x2; ++x, ++out, east += stepEast, north += stepNorth) {
            // Negative positions become large ones, and fail the same test.
            const uint32_t col = static_cast<uint32_t>(east) >> 22;
            const uint32_t row = static_cast<uint32_t>(north) >> 22;
            if (col >= MapFile::kAcross || row >= MapFile::kAcross) {
                continue;
            }
            const MapFile::Tile* tile = mView->tiles[row][col];
            if (!tile) {
                continue;
            }
            if (tile->water) {
                const uint32_t mc = static_cast<uint32_t>(east) >> 15 & 127;
                const uint32_t mr = static_cast<uint32_t>(north) >> 15 & 127;
                if (tile->water[mr * (MapFile::kMask / 8) + mc / 8] >> (mc % 8) & 1) {
                    *out = kWater;
                    continue;
                }
            }
            const uint32_t c  = static_cast<uint32_t>(east) >> 16 & 63;
            const uint32_t n  = static_cast<uint32_t>(north) >> 16 & 63;
            const uint32_t fe = static_cast<uint32_t>(east) >> 8 & 255;
            const uint32_t fn = static_cast<uint32_t>(north) >> 8 & 255;
            const uint8_t* h  = tile->heights + n * MapFile::kSamples + c;
            const uint32_t south = h[0] * (256 - fe) + h[1] * fe;
            const uint32_t norths = h[MapFile::kSamples] * (256 - fe) + h[MapFile::kSamples + 1] * fe;
            *out = mColors[(south * (256 - fn) + norths * fn) >> 16];
        }
    }
}

void MapPainter::paintLines(const Target& target, uint8_t kind, uint16_t color, int32_t width) const
{
    // Out of reach of the target by more than half a line is out of sight.
    const float margin = static_cast<float>(width) + 1.0f;
    const float left   = static_cast<float>(target.x1) - margin;
    const float right  = static_cast<float>(target.x2) + margin;
    const float top    = static_cast<float>(target.y1) - margin;
    const float bottom = static_cast<float>(target.y2) + margin;
    constexpr float kUnit = 1.0f / MapFile::kExtent;
    const float xe = mXEast * kUnit, xn = mXNorth * kUnit;
    const float ye = mYEast * kUnit, yn = mYNorth * kUnit;

    for (int row = 0; row < MapFile::kAcross; ++row) {
        for (int col = 0; col < MapFile::kAcross; ++col) {
            const MapFile::Tile* tile = mView->tiles[row][col];
            if (!tile) {
                continue;
            }
            const float x0 = mX0 + static_cast<float>(col) * mXEast + static_cast<float>(row) * mXNorth;
            const float y0 = mY0 + static_cast<float>(col) * mYEast + static_cast<float>(row) * mYNorth;
            if (y0 + std::max(mYEast, 0.0f) + std::max(mYNorth, 0.0f) < top ||
                y0 + std::min(mYEast, 0.0f) + std::min(mYNorth, 0.0f) > bottom ||
                x0 + std::max(mXEast, 0.0f) + std::max(mXNorth, 0.0f) < left ||
                x0 + std::min(mXEast, 0.0f) + std::min(mXNorth, 0.0f) > right) {
                continue;
            }
            const MapFile::Point* p = tile->points;
            for (uint16_t i = 0; i < tile->lineCount; p += tile->lines[i].points, ++i) {
                if (tile->lines[i].kind != kind) {
                    continue;
                }
                float px = 0.0f, py = 0.0f;
                for (uint16_t k = 0; k < tile->lines[i].points; ++k) {
                    const auto  e = static_cast<float>(p[k].east);
                    const auto  n = static_cast<float>(p[k].north);
                    const float x = x0 + e * xe + n * xn;
                    const float y = y0 + e * ye + n * yn;
                    if (k > 0 && std::max(px, x) >= left && std::min(px, x) <= right &&
                        std::max(py, y) >= top && std::min(py, y) <= bottom) {
                        paintLine(target, px, py, x, y, color, width);
                        if (width > 2) {
                            paintJoint(target, x, y, color, width);
                        }
                    }
                    px = x;
                    py = y;
                }
            }
        }
    }
}
