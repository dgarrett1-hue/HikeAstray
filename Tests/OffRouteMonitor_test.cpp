#include <gtest/gtest.h>

#include "OffRouteMonitor.hpp"

namespace
{

constexpr uint32_t kMinute = 60 * 1000;

/// A monitor fed a position a second.
struct Hike {
    OffRouteMonitor monitor;
    uint32_t now;
    int warnings = 0;
    int backs    = 0;
    int silent   = 0;

    explicit Hike(uint32_t start = 1000) : now(start) { monitor.start(50.0f); }

    void walk(float distance, uint32_t ms)
    {
        for (uint32_t t = 0; t < ms; t += 1000, now += 1000) {
            const auto alert = monitor.update(distance, now);
            if (alert.event == RouteEvent::None) {
                continue;
            }
            silent   += alert.sound ? 0 : 1;
            warnings += alert.event == RouteEvent::OffRoute ? 1 : 0;
            backs    += alert.event == RouteEvent::BackOnRoute ? 1 : 0;
        }
    }
};

} // namespace

TEST(OffRouteMonitor, WarnsOnceOffAndSignalsOnceBack)
{
    Hike h;
    h.walk(10, kMinute);
    EXPECT_EQ(h.monitor.position(), RoutePosition::OnRoute);
    h.walk(60, kMinute);
    EXPECT_EQ(h.warnings, 1);
    EXPECT_EQ(h.monitor.position(), RoutePosition::OffRoute);
    h.walk(10, kMinute);
    EXPECT_EQ(h.warnings, 1);
    EXPECT_EQ(h.backs, 1);
    EXPECT_EQ(h.silent, 0);
}

TEST(OffRouteMonitor, RemindsEveryFiveMinutesUntilBack)
{
    Hike h;
    h.walk(10, kMinute);
    h.walk(80, 5 * kMinute);
    EXPECT_EQ(h.warnings, 1);
    h.walk(80, 5 * 1000);
    EXPECT_EQ(h.warnings, 2);
    h.walk(80, 10 * kMinute);
    EXPECT_EQ(h.warnings, 4);
    h.walk(10, 20 * kMinute);
    EXPECT_EQ(h.warnings, 4);
    EXPECT_EQ(h.backs, 1);
}

TEST(OffRouteMonitor, MuteSilencesThisDepartureOnly)
{
    Hike h;
    h.walk(80, kMinute);
    EXPECT_EQ(h.warnings, 1);
    h.monitor.setMuted(true);
    EXPECT_TRUE(h.monitor.isMuted());
    h.walk(80, 30 * kMinute);
    EXPECT_EQ(h.warnings, 1);
    h.walk(10, kMinute);
    EXPECT_EQ(h.backs, 1);
    EXPECT_EQ(h.silent, 1);   // shown, without a sound
    EXPECT_FALSE(h.monitor.isMuted());

    h.walk(80, kMinute);
    EXPECT_EQ(h.warnings, 2);
    EXPECT_EQ(h.silent, 1);
}

TEST(OffRouteMonitor, UnmutingBringsRemindersBack)
{
    Hike h;
    h.walk(80, kMinute);
    h.monitor.setMuted(true);
    h.walk(80, 2 * kMinute);
    h.monitor.setMuted(false);
    h.walk(80, kMinute);
    EXPECT_EQ(h.warnings, 1);
    h.walk(80, 2 * kMinute);
    EXPECT_EQ(h.warnings, 2);
}

TEST(OffRouteMonitor, CannotBeMutedInAdvance)
{
    Hike h;
    h.walk(10, kMinute);
    h.monitor.setMuted(true);
    EXPECT_FALSE(h.monitor.isMuted());
}

TEST(OffRouteMonitor, IgnoresStrayPositionsAndHoveringAtTheLimit)
{
    Hike h;
    h.walk(10, kMinute);
    for (int i = 0; i < 20; ++i) {
        h.walk(300, 2000);
        h.walk(10, 1000);
    }
    EXPECT_EQ(h.warnings, 0);

    h.walk(60, kMinute);
    for (int i = 0; i < 20; ++i) {   // still not well inside the limit
        h.walk(45, 5000);
        h.walk(55, 5000);
    }
    EXPECT_EQ(h.warnings, 1);
    EXPECT_EQ(h.backs, 0);
}

TEST(OffRouteMonitor, WarnsWhenTheHikeStartsOffTheRoute)
{
    Hike h;
    h.walk(400, kMinute);
    EXPECT_EQ(h.warnings, 1);
}

TEST(OffRouteMonitor, StaysQuietWhenOff)
{
    Hike h;
    h.monitor.start(0.0f);
    h.walk(1000, 10 * kMinute);
    EXPECT_EQ(h.warnings, 0);
    EXPECT_EQ(h.monitor.position(), RoutePosition::Unknown);
}

TEST(OffRouteMonitor, KeepsTimeWhenTheClockWraps)
{
    Hike h(UINT32_MAX - 2 * kMinute);
    h.walk(80, 5 * kMinute);
    EXPECT_EQ(h.warnings, 1);
    h.walk(80, 5 * 1000);
    EXPECT_EQ(h.warnings, 2);
}
