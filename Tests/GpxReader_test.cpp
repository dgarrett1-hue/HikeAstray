#include <gtest/gtest.h>

#include <string>

#include "GpxReader.hpp"

namespace
{

struct Result {
    Route  route;
    bool   held     = true;
    bool   complete = false;
};

/// Feed the text in pieces of @p piece bytes, so tags get split everywhere.
void read(Result& r, const std::string& text, size_t piece)
{
    ASSERT_TRUE(r.route.begin());
    GpxReader reader(r.route);
    for (size_t i = 0; i < text.size() && r.held; i += piece) {
        r.held = reader.feed(text.data() + i, std::min(piece, text.size() - i));
    }
    r.complete = reader.isComplete();
}

const std::string kTrack = R"(<?xml version="1.0" encoding="UTF-8"?>
<gpx version="1.1" creator="a > b" xmlns="http://www.topografix.com/GPX/1/1">
 <!-- <trk><trkseg><trkpt lat="1" lon="1"/></trkseg></trk> -->
 <metadata><name>Test</name><desc><![CDATA[ <trkpt lat="2" lon="2"/> ]]></desc>
  <bounds minlat="47" minlon="8" maxlat="48" maxlon="9"/></metadata>
 <wpt lat="10.0" lon="10.0"><name>Hut</name></wpt>
 <trk><name>T</name><trkseg>
  <trkpt lat="47.0" lon="8.0"><ele>400</ele><time>2026-01-01T00:00:00Z</time></trkpt>
  <trkpt lon='8.0'   lat = '47.01' />
 </trkseg><trkseg>
  <trkpt lat="47.02" lon="8.0"></trkpt>
  <trkpt lat="47.03" lon="8.0"></trkpt>
 </trkseg></trk>
</gpx>
)";

} // namespace

TEST(GpxReader, ReadsTrackPointsHoweverTheFileIsSplit)
{
    for (size_t piece : { size_t(1), size_t(7), size_t(64), size_t(100000) }) {
        SCOPED_TRACE(piece);
        Result r;
        read(r, kTrack, piece);
        EXPECT_TRUE(r.held);
        EXPECT_TRUE(r.complete);
        EXPECT_EQ(r.route.size(), 4u);
        EXPECT_NEAR(r.route.lengthM(), 2 * 1111.9f, 2.0f);
        EXPECT_NEAR(r.route.distanceFrom(Geo::point(47.005, 8.0)), 0.0f, 0.1f);
        // The gap between the segments is not part of the route.
        EXPECT_NEAR(r.route.distanceFrom(Geo::point(47.015, 8.0)), 556.0f, 1.0f);
    }
}

TEST(GpxReader, UsesRoutePointsOnlyWithoutATrack)
{
    const std::string rte = R"(<rte><rtept lat="1" lon="1"/><rtept lat="1.001" lon="1"/><rtept lat="1.002" lon="1"/></rte>)";
    Result only;
    read(only, "<gpx>" + rte + "</gpx>", 5);
    EXPECT_EQ(only.route.size(), 3u);

    for (bool routeFirst : { true, false }) {
        SCOPED_TRACE(routeFirst);
        const std::string trk = R"(<trk><trkseg><trkpt lat="5" lon="5"/><trkpt lat="5.001" lon="5"/></trkseg></trk>)";
        Result both;
        read(both, "<gpx>" + (routeFirst ? rte + trk : trk + rte) + "</gpx>", 5);
        EXPECT_EQ(both.route.size(), 2u);
        EXPECT_NEAR(both.route.distanceFrom(Geo::point(5.0, 5.0)), 0.0f, 0.1f);
        EXPECT_NEAR(both.route.lengthM(), 111.2f, 0.5f);
    }
}

TEST(GpxReader, AcceptsNamespacePrefixesAndNumberForms)
{
    Result r;
    read(r, R"(<g:gpx><g:trk><g:trkseg><g:trkpt lat="-3.35e1" lon="+151.2093000000000000000001"/>)"
            R"(<g:trkpt lat=" -33.501 " lon="1512093e-4"/></g:trkseg></g:trk></g:gpx>)", 9);
    EXPECT_TRUE(r.complete);
    ASSERT_EQ(r.route.size(), 2u);
    EXPECT_NEAR(r.route.distanceFrom(Geo::point(-33.5005, 151.2093)), 0.0f, 0.1f);
    EXPECT_NEAR(r.route.lengthM(), 111.2f, 0.5f);
}

TEST(GpxReader, LeavesOutPointsThatAreNotPositions)
{
    Result r;
    read(r, R"(<gpx><trk><trkseg><trkpt lat="47" lon="8"/><trkpt lat="abc" lon="8"/><trkpt lat="95" lon="8"/>)"
            R"(<trkpt lon="8"/><trkpt/><trkpt lat="47.1x" lon="8"/><trkpt lat="47.001" lon="8"/></trkseg></trk></gpx>)", 11);
    EXPECT_EQ(r.route.size(), 2u);
    EXPECT_NEAR(r.route.lengthM(), 111.2f, 0.5f);
}

TEST(GpxReader, NoticesAFileCutShort)
{
    Result r;
    read(r, kTrack.substr(0, kTrack.size() - 20), 16);
    EXPECT_TRUE(r.held);
    EXPECT_FALSE(r.complete);
}
