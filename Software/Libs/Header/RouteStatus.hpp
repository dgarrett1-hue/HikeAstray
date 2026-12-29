/**
 ******************************************************************************
 * @file    RouteStatus.hpp
 * @brief   What the service tells the GUI about routes.
 ******************************************************************************
 */

#ifndef ROUTE_STATUS_HPP
#define ROUTE_STATUS_HPP

#include <cstdint>

/// What became of the chosen route's file.
enum class RouteLoad : uint8_t {
    None,         ///< No route chosen
    Loading,
    Ready,
    NotFound,     ///< The file is no longer in the Routes folder
    ReadError,
    Incomplete,   ///< The file ends early: a copy cut short, or not GPX
    NoRoute,      ///< No track or route in it
    TooComplex,
    NoMemory,
};

/// Where the hiker is relative to the route.
enum class RoutePosition : uint8_t {
    Unknown,      ///< No route, no fix yet, or the warning is set to OFF
    OnRoute,
    OffRoute,
};

enum class RouteEvent : uint8_t {
    None,
    OffRoute,     ///< Just left the route, or still off it at a reminder
    BackOnRoute,
};

#endif // ROUTE_STATUS_HPP
