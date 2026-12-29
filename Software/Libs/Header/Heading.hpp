/**
 ******************************************************************************
 * @file    Heading.hpp
 * @brief   Direction of travel, from the positions of the last half minute.
 *
 * The direction is that from the latest position at least kMinMoveM away to
 * the present one. That distance is well above the position noise, so the
 * direction is steady, and a hiker who stands still keeps the last one.
 ******************************************************************************
 */

#ifndef HEADING_HPP
#define HEADING_HPP

#include <cmath>
#include <cstddef>

#include "GeoMath.hpp"

class Heading
{
public:
    static constexpr float  kMinMoveM = 10.0f;
    static constexpr size_t kHistory  = 32;    ///< Positions, one a second

    void reset()
    {
        restart();
        mKnown = false;
    }

    /// Forget the positions but keep the direction, as after a pause.
    void restart() { mCount = 0; }

    void add(const Geo::Point& p)
    {
        const Geo::Plane plane(p);
        const size_t held = mCount < kHistory ? mCount : kHistory;
        for (size_t back = 1; back <= held; ++back) {
            const Geo::Point& old = mPoints[(mCount - back) % kHistory];
            if (plane.distanceTo(old) >= kMinMoveM) {
                const Geo::Plane::Vec v = plane.toPlane(old);
                mRadians = atan2f(-v.x, -v.y);
                mKnown   = true;
                break;
            }
        }
        mPoints[mCount++ % kHistory] = p;
    }

    bool  isKnown() const { return mKnown; }
    float radians() const { return mRadians; }   ///< Clockwise from north

private:
    Geo::Point mPoints[kHistory];
    size_t     mCount   = 0;
    float      mRadians = 0.0f;
    bool       mKnown   = false;
};

#endif // HEADING_HPP
