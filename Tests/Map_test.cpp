#include <gtest/gtest.h>

#include <cmath>

#include "Heading.hpp"
#include "MapView.hpp"
#include "gui/widgets/MapProjection.hpp"

namespace
{

const Geo::Point kHere = Geo::point(47.0, 8.0);

Geo::Point at(float east, float north, const Geo::Point& from = kHere)
{
    return Geo::Plane(from).fromPlane({ east, north });
}

float metres(int16_t units, float radius) { return units * radius / MapLines::kUnits; }

constexpr float kDegree = 3.14159265f / 180.0f;

} // namespace

TEST(Map, PlaneGoesBothWays)
{
    const auto v = Geo::Plane(kHere).toPlane(at(-1234.0f, 567.0f));
    EXPECT_NEAR(v.x, -1234.0f, 0.05f);
    EXPECT_NEAR(v.y, 567.0f, 0.05f);
}

TEST(Map, CutsALineThatCrossesTheView)
{
    // Both ends are 50 km away; only the middle is on the map.
    Route route;
    ASSERT_TRUE(route.begin(64));
    route.add(at(-50000, 20), true);
    route.add(at(50000, 20), false);
    MapLines lines;
    buildMapLines(lines, route, kHere, 100.0f);
    ASSERT_EQ(lines.count, 2);
    EXPECT_TRUE(lines.points[0].startsLine);
    EXPECT_FALSE(lines.points[1].startsLine);
    EXPECT_NEAR(metres(lines.points[0].east, 100), -150.0f, 0.5f);
    EXPECT_NEAR(metres(lines.points[1].east, 100), 150.0f, 0.5f);
    EXPECT_NEAR(metres(lines.points[0].north, 100), 20.0f, 1.0f);
}

TEST(Map, LeavesOutWhatIsElsewhereAndRestartsLinesThatReturn)
{
    Route route;
    ASSERT_TRUE(route.begin(64));
    route.add(at(-10, 0), true);
    route.add(at(1000, 0), false);     // out to the east
    route.add(at(1000, 50), false);
    route.add(at(-10, 50), false);     // and back
    route.add(at(5000, 5000), true);   // never near
    route.add(at(6000, 5000), false);
    MapLines lines;
    buildMapLines(lines, route, kHere, 100.0f);
    ASSERT_EQ(lines.count, 4);
    EXPECT_TRUE(lines.points[0].startsLine);
    EXPECT_TRUE(lines.points[2].startsLine);   // no line down the edge of the map
}

TEST(Map, ThinsDenseLinesButKeepsTheirEnds)
{
    Route route;
    ASSERT_TRUE(route.begin(4096));
    for (int i = 0; i <= 2000; ++i) {
        route.add(at(static_cast<float>(i), 0), i == 0);
    }
    MapLines lines;
    buildMapLines(lines, route, kHere, 5000.0f);
    EXPECT_LT(lines.count, 30);
    EXPECT_NEAR(metres(lines.points[lines.count - 1].east, 5000), 2000.0f, 2.0f);
}

TEST(Map, ATangleStillFitsAsAWhole)
{
    Route route;
    ASSERT_TRUE(route.begin(8192));
    for (int i = 0; i < 6000; ++i) {
        const float a = i * 0.7f;
        route.add(at(i / 65.0f * cosf(a), i / 65.0f * sinf(a)), i == 0);
    }
    MapLines lines;
    buildMapLines(lines, route, kHere, 100.0f);
    ASSERT_LE(lines.count, MapLines::kMaxPoints);
    ASSERT_GT(lines.count, 2);
}

TEST(Map, ThePathReachesTheHiker)
{
    Route path;
    ASSERT_TRUE(path.begin(64, Route::kAnyToleranceM));
    path.add(at(0, -40), true);
    path.add(at(0, -3), false);
    MapLines lines;
    buildMapLines(lines, path, kHere, 100.0f, &kHere);
    ASSERT_GE(lines.count, 2);
    EXPECT_EQ(lines.points[lines.count - 1].east, 0);
    EXPECT_EQ(lines.points[lines.count - 1].north, 0);

    path.restart();
    buildMapLines(lines, path, kHere, 100.0f, &kHere);
    EXPECT_EQ(lines.count, 0);
}

TEST(Map, AVeryLongPathFitsAndStaysAccurate)
{
    Route path;   // 200 km of bends, at the service's size
    ASSERT_TRUE(path.begin(2048, Route::kAnyToleranceM));
    Geo::Point p = kHere;
    for (int i = 0; i < 50000; ++i) {
        p = at(3.0f * sinf(i / 20.0f), 3.0f, p);
        ASSERT_TRUE(path.add(p, i == 0));
    }
    EXPECT_LE(path.toleranceM(), 32.0f);
}

TEST(Heading, FollowsTheDirectionOfTravel)
{
    for (int degrees : { 0, 45, 90, 180, 270 }) {
        SCOPED_TRACE(degrees);
        Heading heading;
        const float a = degrees * kDegree;
        for (int i = 0; i < 5; ++i) {
            heading.add(at(1.4f * i * sinf(a), 1.4f * i * cosf(a)));
        }
        EXPECT_FALSE(heading.isKnown());   // under 10 m so far
        for (int i = 5; i < 20; ++i) {
            heading.add(at(1.4f * i * sinf(a), 1.4f * i * cosf(a)));
        }
        ASSERT_TRUE(heading.isKnown());
        EXPECT_NEAR(remainderf(heading.radians() - a, 360 * kDegree), 0.0f, 0.02f);
    }
}

TEST(Heading, HoldsWhileStandingStill)
{
    Heading heading;
    for (int i = 0; i < 20; ++i) {
        heading.add(at(1.4f * i, 0));
    }
    for (int i = 0; i < 200; ++i) {
        heading.add(at(27.0f + 2.0f * sinf(i * 1.3f), 2.0f * cosf(i * 2.1f)));
    }
    EXPECT_NEAR(heading.radians(), 90 * kDegree, 25 * kDegree);
}

TEST(Projection, PutsTheDirectionOfTravelUp)
{
    const MapProjection east(kHere, 104.0f, 90 * kDegree);   // 1 m to a pixel
    const auto ahead = east.toScreen({ 50, 0 });
    EXPECT_NEAR(ahead.x, 120, 0.01f);
    EXPECT_NEAR(ahead.y, 70, 0.01f);
    const auto north = east.toScreen({ 0, 50 });             // north is on the left
    EXPECT_NEAR(north.x, 70, 0.01f);
    EXPECT_NEAR(north.y, 120, 0.01f);
}

TEST(Projection, FindsTheCoordinatesUnderAPixel)
{
    const MapProjection projection(kHere, 250.0f, 217 * kDegree);
    const auto pixel = projection.toScreen({ 60, -90 });
    const auto v = Geo::Plane(kHere).toPlane(projection.toPosition(pixel));
    EXPECT_NEAR(v.x, 60, 0.1f);
    EXPECT_NEAR(v.y, -90, 0.1f);
}
