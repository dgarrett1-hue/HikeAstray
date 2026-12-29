/**
 ******************************************************************************
 * @file    OffRouteMonitor.cpp
 * @brief   Decides when to warn (see OffRouteMonitor.hpp).
 ******************************************************************************
 */

#include "OffRouteMonitor.hpp"

void OffRouteMonitor::start(float limitM)
{
    mLimitM   = limitM;
    mPosition = RoutePosition::Unknown;
    mConfirm  = 0;
    mMuted    = false;
}

void OffRouteMonitor::setMuted(bool muted)
{
    mMuted = muted && mPosition == RoutePosition::OffRoute;
}

OffRouteMonitor::Alert OffRouteMonitor::update(float distanceM, uint32_t nowMs)
{
    if (!isActive()) {
        return {};
    }

    const bool wasOff = mPosition == RoutePosition::OffRoute;
    const bool isOff  = distanceM > (wasOff ? mLimitM * kRejoinRatio : mLimitM);

    if (isOff == wasOff) {
        mConfirm = 0;
        if (!wasOff) {
            mPosition = RoutePosition::OnRoute;
            return {};
        }
        if (!mMuted && nowMs - mWarnedMs >= kReminderMs) {
            mWarnedMs = nowMs;
            return { RouteEvent::OffRoute, true };
        }
        return {};
    }

    if (++mConfirm < kConfirmFixes) {
        return {};
    }
    mConfirm = 0;

    if (isOff) {
        mPosition = RoutePosition::OffRoute;
        mWarnedMs = nowMs;
        return { RouteEvent::OffRoute, true };
    }
    const bool sound = !mMuted;
    mPosition = RoutePosition::OnRoute;
    mMuted    = false;
    return { RouteEvent::BackOnRoute, sound };
}
