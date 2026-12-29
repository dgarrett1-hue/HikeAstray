/**
 ******************************************************************************
 * @file    OffRouteMonitor.hpp
 * @brief   Decides when to warn that the hiker has left the route.
 *
 * Fed the distance to the route with each GPS position. Leaving and rejoining
 * each need kConfirmFixes positions in a row, and rejoining needs a distance
 * a little inside the limit, so a stray position or a path along the limit
 * does not set off a string of alerts.
 *
 * Mute lasts until the hiker is back on the route: the next time they leave
 * it, they are warned again.
 ******************************************************************************
 */

#ifndef OFF_ROUTE_MONITOR_HPP
#define OFF_ROUTE_MONITOR_HPP

#include <cstdint>

#include "RouteStatus.hpp"

class OffRouteMonitor
{
public:
    static constexpr uint32_t kReminderMs   = 5 * 60 * 1000;
    static constexpr uint8_t  kConfirmFixes = 3;
    static constexpr float    kRejoinRatio  = 0.8f;   ///< Of the limit

    struct Alert {
        RouteEvent event = RouteEvent::None;
        bool       sound = false;   ///< False when muted
    };

    void start(float limitM);
    void stop() { start(0.0f); }
    bool isActive() const { return mLimitM > 0.0f; }

    /// A new position, @p distanceM from the route, at @p nowMs.
    Alert update(float distanceM, uint32_t nowMs);

    /// Silence the reminders until back on the route. Does nothing on it.
    void setMuted(bool muted);
    bool isMuted() const { return mMuted; }

    RoutePosition position() const { return mPosition; }

private:
    float         mLimitM    = 0.0f;   ///< 0: off
    RoutePosition mPosition  = RoutePosition::Unknown;
    uint8_t       mConfirm   = 0;      ///< Positions in a row that say otherwise
    bool          mMuted     = false;
    uint32_t      mWarnedMs  = 0;
};

#endif // OFF_ROUTE_MONITOR_HPP
