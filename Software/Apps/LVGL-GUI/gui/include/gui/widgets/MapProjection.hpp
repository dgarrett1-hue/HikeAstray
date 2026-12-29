/**
 ******************************************************************************
 * @file    MapProjection.hpp
 * @brief   Between the ground around the hiker and the pixels of the map.
 *
 * The hiker is in the middle and their direction of travel points up.
 ******************************************************************************
 */

#ifndef MAP_PROJECTION_HPP
#define MAP_PROJECTION_HPP

#include <cmath>
#include <cstdint>

#include "GeoMath.hpp"

struct MapProjection {
    static constexpr float kCentrePx = 120.0f;
    static constexpr float kRadiusPx = 104.0f;   ///< The map's edge; the rim outside is for the key hints

    struct Pixel { float x, y; };

    MapProjection() = default;
    MapProjection(const Geo::Point& centre, float radiusM, float headingRad)
        : centre(centre)
        , metresPerPixel(radiusM / kRadiusPx)
        , sinH(sinf(headingRad))
        , cosH(cosf(headingRad))
    {
    }

    Pixel toScreen(const Geo::Plane::Vec& ground) const
    {
        return { kCentrePx + (ground.x * cosH - ground.y * sinH) / metresPerPixel,
                 kCentrePx - (ground.x * sinH + ground.y * cosH) / metresPerPixel };
    }

    /// Metres east and north of the hiker.
    Geo::Plane::Vec toGround(const Pixel& p) const
    {
        const float right = (p.x - kCentrePx) * metresPerPixel;
        const float ahead = (kCentrePx - p.y) * metresPerPixel;
        return { right * cosH + ahead * sinH, ahead * cosH - right * sinH };
    }

    /// The coordinates under a pixel, to look up its elevation.
    Geo::Point toPosition(const Pixel& p) const { return Geo::Plane(centre).fromPlane(toGround(p)); }

    Geo::Point centre;
    float      metresPerPixel = 1.0f;
    float      sinH           = 0.0f;
    float      cosH           = 1.0f;
};

#endif // MAP_PROJECTION_HPP
