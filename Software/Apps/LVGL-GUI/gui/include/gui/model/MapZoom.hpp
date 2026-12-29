/**
 ******************************************************************************
 * @file    MapZoom.hpp
 * @brief   The map's zoom levels, from near to far.
 *
 * To add, drop or change a level, edit the table: the zoom keys, the scale bar
 * and what the service sends all follow it. A background that comes in
 * several resolutions can pick one by the level's radius.
 ******************************************************************************
 */

#ifndef MAP_ZOOM_HPP
#define MAP_ZOOM_HPP

#include <cstdint>

namespace MapZoom
{

struct Level {
    float       radiusM;       ///< From the hiker to the edge of the map
    float       scaleM;        ///< Length of the scale bar
    const char* scaleText;
    float       scaleFt;       ///< The same with imperial units
    const char* scaleTextFt;
};

inline constexpr Level kLevels[] = {
    {   50.0f,   20.0f, "20 m",     50.0f, "50 ft"   },
    {  100.0f,   50.0f, "50 m",    150.0f, "150 ft"  },
    {  250.0f,  100.0f, "100 m",   300.0f, "300 ft"  },
    {  500.0f,  200.0f, "200 m",   600.0f, "600 ft"  },
    { 1000.0f,  500.0f, "500 m",  1320.0f, "1/4 mi"  },
    { 2500.0f, 1000.0f, "1 km",   2640.0f, "1/2 mi"  },
    { 5000.0f, 2000.0f, "2 km",   5280.0f, "1 mi"    },
};

inline constexpr uint8_t kCount   = sizeof(kLevels) / sizeof(kLevels[0]);
inline constexpr uint8_t kDefault = 2;

} // namespace MapZoom

#endif // MAP_ZOOM_HPP
