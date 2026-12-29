#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "Route.hpp"

namespace
{

constexpr double kMetresPerDegree = 111194.93;

/// A point @p north and @p east metres from (lat, lon).
Geo::Point offset(double lat, double lon, double north, double east)
{
    return Geo::point(lat + north / kMetresPerDegree,
                      lon + east / (kMetresPerDegree * std::cos(lat * M_PI / 180.0)));
}

} // namespace

TEST(Geo, MeasuresKnownDistances)
{
    // One degree of latitude, and one of longitude at 60 degrees north.
    EXPECT_NEAR(Geo::Plane(Geo::point(51.0, 0.0)).distanceTo(Geo::point(52.0, 0.0)), 111195.0f, 20.0f);
    EXPECT_NEAR(Geo::Plane(Geo::point(60.0, 10.0)).distanceTo(Geo::point(60.0, 11.0)), 55597.0f, 20.0f);
}

TEST(Route, DistanceToTheMiddleAndEndsOfALine)
{
    Route route;
    ASSERT_TRUE(route.begin());
    ASSERT_TRUE(route.add(offset(47.0, 8.0, 0, 0), true));
    EXPECT_FALSE(route.isUsable());
    ASSERT_TRUE(route.add(offset(47.0, 8.0, 0, 1000), false));
    EXPECT_TRUE(route.isUsable());

    EXPECT_NEAR(route.lengthM(), 1000.0f, 1.0f);
    EXPECT_NEAR(route.distanceFrom(offset(47.0, 8.0, 0, 500)), 0.0f, 0.1f);
    EXPECT_NEAR(route.distanceFrom(offset(47.0, 8.0, 70, 500)), 70.0f, 0.5f);
    EXPECT_NEAR(route.distanceFrom(offset(47.0, 8.0, -30, -40)), 50.0f, 0.5f);
    EXPECT_NEAR(route.distanceFrom(offset(47.0, 8.0, 0, 1200)), 200.0f, 1.0f);
}

TEST(Route, DoesNotJoinSeparateLines)
{
    Route route;
    ASSERT_TRUE(route.begin());
    route.add(offset(47.0, 8.0, 0, 0), true);
    route.add(offset(47.0, 8.0, 0, 100), false);
    route.add(offset(47.0, 8.0, 0, 1100), true);
    route.add(offset(47.0, 8.0, 0, 1200), false);

    EXPECT_NEAR(route.distanceFrom(offset(47.0, 8.0, 0, 600)), 500.0f, 1.0f);
    EXPECT_NEAR(route.lengthM(), 200.0f, 1.0f);
}

TEST(Route, CrossesTheDateLineAndEquator)
{
    Route route;
    ASSERT_TRUE(route.begin());
    route.add(Geo::point(-0.001, 179.999), true);
    route.add(Geo::point(0.001, -179.999), false);

    EXPECT_NEAR(route.lengthM(), 314.5f, 1.0f);
    EXPECT_NEAR(route.distanceFrom(Geo::point(0.0, 180.0)), 0.0f, 0.1f);
    EXPECT_NEAR(route.distanceFrom(Geo::point(0.0, -180.0)), 0.0f, 0.1f);
}

TEST(Route, KeepsAVeryLongRouteAccurateInFixedMemory)
{
    // 100,000 points, one every 3 m, of a path that keeps winding.
    Route route;
    ASSERT_TRUE(route.begin());
    std::vector<Geo::Point> path;
    double lat = 46.0, lon = 7.0;
    for (int i = 0; i < 100000; ++i) {
        const double heading = 1.2 * std::sin(i / 25.0) + 0.7 * std::sin(i / 141.0);
        lon += 3.0 * std::sin(heading) / (kMetresPerDegree * std::cos(lat * M_PI / 180.0));
        lat += 3.0 * std::cos(heading) / kMetresPerDegree;
        path.push_back(Geo::point(lat, lon));
        ASSERT_TRUE(route.add(path.back(), i == 0));
    }
    EXPECT_LE(route.size(), Route::kCapacity);
    EXPECT_NEAR(route.lengthM(), 300000.0f, 1500.0f);

    // No original point is further off than the tolerances used add up to.
    float worst = 0.0f;
    for (size_t i = 0; i < path.size(); i += 97) {
        worst = std::max(worst, route.distanceFrom(path[i]));
    }
    EXPECT_LE(worst, 2.0f * route.toleranceM());
    RecordProperty("worst", std::to_string(worst));
}

TEST(Route, RefusesARouteThatCannotBeHeldAccurately)
{
    Route route;
    ASSERT_TRUE(route.begin(64));
    bool held = true;
    for (int i = 0; i < 500 && held; ++i) {
        held = route.add(offset(47.0, 8.0, i * 100.0, (i % 2) * 500.0), i == 0);
    }
    EXPECT_FALSE(held);
}

TEST(Route, LeavesOutLinesOfOnePoint)
{
    Route route;
    ASSERT_TRUE(route.begin(8));
    for (int i = 0; i < 100; ++i) {
        ASSERT_TRUE(route.add(offset(47.0, 8.0, i, 0), true));
    }
    EXPECT_FALSE(route.isUsable());
    EXPECT_EQ(route.size(), 1u);
}
