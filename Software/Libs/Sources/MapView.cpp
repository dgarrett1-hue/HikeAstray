/**
 ******************************************************************************
 * @file    MapView.cpp
 * @brief   Cuts lines to the map's surroundings (see MapView.hpp).
 ******************************************************************************
 */

#include "MapView.hpp"

#include <algorithm>
#include <cmath>

namespace
{

/// Half the side of the square kept, in view radii. More than 1 so that the
/// lines still reach the edge when the hiker has moved on a little.
constexpr float kHalfSide = 1.5f;

/// Points closer than this are not told apart: about 4 pixels.
/// Shorter pieces would look jagged, as the ends are rounded to whole pixels.
constexpr float kSpacing = 1.0f / 25.0f;

using Vec = Geo::Plane::Vec;

/// Cut the line to the square. False if all of it is outside; @p fromCut and
/// @p toCut say which ends moved.
bool cut(Vec& from, Vec& to, float half, bool& fromCut, bool& toCut)
{
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    float t0 = 0.0f;
    float t1 = 1.0f;
    const float p[4] = { -dx, dx, -dy, dy };
    const float q[4] = { from.x + half, half - from.x, from.y + half, half - from.y };
    for (int i = 0; i < 4; ++i) {
        if (p[i] == 0.0f) {
            if (q[i] < 0.0f) {
                return false;
            }
        } else if (p[i] < 0.0f) {
            t0 = std::max(t0, q[i] / p[i]);
        } else {
            t1 = std::min(t1, q[i] / p[i]);
        }
    }
    if (t0 > t1) {
        return false;
    }
    fromCut = t0 > 0.0f;
    toCut   = t1 < 1.0f;
    const Vec start = from;
    if (fromCut) {
        from = { start.x + t0 * dx, start.y + t0 * dy };
    }
    if (toCut) {
        to = { start.x + t1 * dx, start.y + t1 * dy };
    }
    return true;
}

/// Writes points to a MapLines, leaving out those too close to the last.
class Writer
{
public:
    Writer(MapLines& out, float radiusM, float spacingM)
        : mOut(out)
        , mScale(MapLines::kUnits / radiusM)
        , mSpacing2(spacingM * spacingM)
    {
        mOut.count = 0;
    }

    void line(const Vec& from, const Vec& to, bool joined, bool ends)
    {
        if (!joined || !mOpen) {
            end();
            put(from, true);
            mOpen = true;
        }
        const float dx = to.x - mLast.x;
        const float dy = to.y - mLast.y;
        if (ends || dx * dx + dy * dy >= mSpacing2) {
            put(to, false);
        } else {
            mHeld    = to;
            mHasHeld = true;
        }
        if (ends) {
            mOpen = false;
        }
    }

    /// The line stops here: write a point held back.
    void end()
    {
        if (mHasHeld) {
            put(mHeld, false);
        }
        mOpen = false;
    }

    bool isFull() const { return mFull; }

private:
    void put(const Vec& v, bool startsLine)
    {
        mHasHeld = false;
        mLast    = v;
        if (mOut.count == MapLines::kMaxPoints) {
            mFull = true;
            return;
        }
        mOut.points[mOut.count++] = { static_cast<int16_t>(lroundf(v.x * mScale)),
                                      static_cast<int16_t>(lroundf(v.y * mScale)), startsLine };
    }

    MapLines& mOut;
    float     mScale;
    float     mSpacing2;
    Vec       mLast {};
    Vec       mHeld {};
    bool      mHasHeld = false;
    bool      mOpen    = false;
    bool      mFull    = false;
};

bool build(MapLines& out, const Route& source, const Geo::Point& centre, float radiusM,
           const Geo::Point* tail, float spacingM)
{
    const Geo::Plane plane(centre);
    const float half = kHalfSide * radiusM;
    Writer writer(out, radiusM, spacingM);

    const size_t count = source.size() + (tail != nullptr && source.size() > 0 ? 1 : 0);
    Vec previous {};
    for (size_t i = 0; i < count && !writer.isFull(); ++i) {
        const bool isTail = i == source.size();
        const Vec  point  = plane.toPlane(isTail ? *tail : source.point(i));
        if (!isTail && source.startsLine(i)) {
            writer.end();
        } else {
            Vec  from = previous;
            Vec  to   = point;
            bool fromCut = false;
            bool toCut   = false;
            if (cut(from, to, half, fromCut, toCut)) {
                writer.line(from, to, !fromCut, toCut);
            } else {
                writer.end();
            }
        }
        previous = point;
    }
    writer.end();
    return !writer.isFull();
}

} // namespace

void buildMapLines(MapLines& out, const Route& source, const Geo::Point& centre, float radiusM,
                   const Geo::Point* tail)
{
    // Rarely more than one pass: a dense tangle is thinned until it fits.
    float spacing = radiusM * kSpacing;
    for (int pass = 0; pass < 5 && !build(out, source, centre, radiusM, tail, spacing); ++pass) {
        spacing *= 2.0f;
    }
}
