/**
 ******************************************************************************
 * @file    GeoMath.hpp
 * @brief   Distances over a few kilometres, on coordinates packed in integers.
 *
 * A coordinate is a binary angle: the full circle is 2^32, so one unit is
 * about 9 mm and a longitude difference wraps correctly across 180 degrees.
 * Distances use a flat plane around the first point given, which is exact
 * enough at the ranges an off-route check looks at.
 ******************************************************************************
 */

#ifndef GEO_MATH_HPP
#define GEO_MATH_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Geo
{

struct Point {
    int32_t lat = 0;
    int32_t lon = 0;

    bool operator==(const Point& o) const { return lat == o.lat && lon == o.lon; }
};

inline int32_t fromDegrees(double degrees)
{
    const double units = degrees * (4294967296.0 / 360.0);
    // By way of int64_t and uint32_t, so that 180 degrees wraps to -180.
    return static_cast<int32_t>(static_cast<uint32_t>(
        static_cast<int64_t>(units + (units < 0.0 ? -0.5 : 0.5))));
}

inline Point point(double latDeg, double lonDeg)
{
    return { fromDegrees(latDeg), fromDegrees(lonDeg) };
}

/// The plane around one point: distances from it to points and lines.
class Plane
{
public:
    struct Vec { float x, y; };   ///< Metres east and north

    explicit Plane(const Point& origin)
        : mOrigin(origin)
        , mLonScale(kMetresPerUnit * cosf(static_cast<float>(origin.lat) * kRadiansPerUnit))
    {
    }

    /// Metres from the origin to @p p.
    float distanceTo(const Point& p) const
    {
        const Vec v = toPlane(p);
        return sqrtf(v.x * v.x + v.y * v.y);
    }

    /// Square of the metres from the origin to the nearest point of the
    /// straight line from @p a to @p b.
    float squaredDistanceTo(const Point& a, const Point& b) const
    {
        const Vec   va = toPlane(a);
        const Vec   vb = toPlane(b);
        const float dx = vb.x - va.x;
        const float dy = vb.y - va.y;
        const float along = -(va.x * dx + va.y * dy);
        if (along <= 0.0f) {
            return va.x * va.x + va.y * va.y;
        }
        const float length2 = dx * dx + dy * dy;
        if (along >= length2) {
            return vb.x * vb.x + vb.y * vb.y;
        }
        const float t = along / length2;
        const float x = va.x + t * dx;
        const float y = va.y + t * dy;
        return x * x + y * y;
    }

    /// Where @p p is from the origin.
    Vec toPlane(const Point& p) const
    {
        // Unsigned subtraction: a longitude difference may wrap.
        const auto dLon = static_cast<int32_t>(static_cast<uint32_t>(p.lon) - static_cast<uint32_t>(mOrigin.lon));
        const auto dLat = static_cast<int32_t>(static_cast<uint32_t>(p.lat) - static_cast<uint32_t>(mOrigin.lat));
        return { static_cast<float>(dLon) * mLonScale, static_cast<float>(dLat) * kMetresPerUnit };
    }

    /// The point @p v from the origin.
    Point fromPlane(const Vec& v) const
    {
        const auto dLat = static_cast<int32_t>(v.y / kMetresPerUnit);
        const auto dLon = static_cast<int32_t>(v.x / mLonScale);
        return { static_cast<int32_t>(static_cast<uint32_t>(mOrigin.lat) + static_cast<uint32_t>(dLat)),
                 static_cast<int32_t>(static_cast<uint32_t>(mOrigin.lon) + static_cast<uint32_t>(dLon)) };
    }

private:
    static constexpr float kMetresPerUnit  = 40030173.6f / 4294967296.0f;   // mean Earth circumference
    static constexpr float kRadiansPerUnit = 6.28318531f / 4294967296.0f;

    Point mOrigin;
    float mLonScale;
};

} // namespace Geo

#endif // GEO_MATH_HPP
