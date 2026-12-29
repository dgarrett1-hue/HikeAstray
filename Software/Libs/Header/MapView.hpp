/**
 ******************************************************************************
 * @file    MapView.hpp
 * @brief   What the map shows around the hiker, as the service sends it.
 *
 * The service cuts the route and the hiker's path to a square around the
 * position and drops points too close together to tell apart on the screen.
 * The GUI turns and scales the result.
 ******************************************************************************
 */

#ifndef MAP_VIEW_HPP
#define MAP_VIEW_HPP

#include <cstddef>
#include <cstdint>

#include "GeoMath.hpp"
#include "Route.hpp"

/// A polyline, or several, in the ground plane around the view's centre.
struct MapLines {
    static constexpr size_t kMaxPoints = 300;
    static constexpr float  kUnits     = 8192.0f;   ///< One view radius

    struct Point {
        int16_t east;         ///< In 1/kUnits of the view radius
        int16_t north;
        bool    startsLine;
    };

    uint16_t count = 0;
    Point    points[kMaxPoints];
};

struct MapView {
    bool       valid        = false;   ///< False until the first position
    Geo::Point centre;                 ///< The hiker
    float      radiusM      = 0.0f;    ///< What the lines were cut and thinned for
    bool       headingKnown = false;
    float      headingRad   = 0.0f;    ///< Direction of travel, clockwise from north
    MapLines   route;
    MapLines   path;
};

/// Cut @p source to the surroundings of @p centre. With @p tail, its last line
/// goes on to that point.
void buildMapLines(MapLines& out, const Route& source, const Geo::Point& centre, float radiusM,
                   const Geo::Point* tail = nullptr);

#endif // MAP_VIEW_HPP
