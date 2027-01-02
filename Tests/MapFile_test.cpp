// The map file and its painting, on a map that HikeAstray-Maps wrote: see its
// tests/make_fixture.py for what is in it.
#include <gtest/gtest.h>

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "KernelTestDoubles.hpp"
#include "SDK/GUI/Color.hpp"
#include "gui/model/MapFile.hpp"
#include "gui/widgets/MapPainter.hpp"

using SDK::TestSupport::KernelFixture;
using namespace SDK::GUI;

namespace
{

constexpr const char* kPath = "Routes/tiny.hmap";
constexpr float kTile = 640.0f;
constexpr float kEast = 1.5707963f;

std::string fixture()
{
    std::ifstream in(TEST_DATA "/tiny.hmap", std::ios::binary);
    return { std::istreambuf_iterator<char>(in), {} };
}

/// Metres from the south-west corner of the near level.
Geo::Point at(float east, float north) { return Geo::Plane(Geo::point(47.0, 8.0)).fromPlane({ east, north }); }

uint16_t rgb565(uint32_t c) { return static_cast<uint16_t>((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F)); }

class MapFileTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_GT(fixture().size(), 1000u);
        f.fileSystem.seedFile(kPath, fixture());
    }

    /// The screen, painted in strips as LVGL does.
    std::vector<uint16_t> paint(const Geo::Point& centre, uint8_t zoom, float heading, int strip = 30)
    {
        std::vector<uint16_t> screen(240 * 240, 0);
        const float radius = MapZoom::kLevels[zoom].radiusM;
        if (const MapFile::View* view = map.view(centre, radius)) {
            MapPainter painter;
            painter.setView(*view, map, MapProjection(centre, radius, heading), zoom);
            for (int y = 0; y < 240; y += strip) {
                painter.paint({ &screen[240 * y], 240, 0, y, 239, std::min(y + strip, 240) - 1 });
            }
        }
        return screen;
    }

    KernelFixture f;
    MapFile map { f.kernel };
};

} // namespace

TEST_F(MapFileTest, FindsTheMapBesideTheRoute)
{
    EXPECT_FALSE(map.open(""));
    EXPECT_FALSE(map.open("other.gpx"));
    EXPECT_EQ(map.view(at(10, 10), 250), nullptr);
    EXPECT_TRUE(map.open("tiny.GPX"));
    EXPECT_TRUE(map.open("tiny.GPX"));
    ASSERT_EQ(map.bandCount(), 2);
    EXPECT_EQ(map.bands()[0], 64);
    EXPECT_EQ(map.bands()[1], 128);
    map.close();
    EXPECT_FALSE(map.isOpen());
    EXPECT_EQ(map.view(at(10, 10), 250), nullptr);
}

TEST_F(MapFileTest, BringsInTheTilesAround)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    // Close to the corner of four tiles
    const MapFile::View* view = map.view(at(kTile + 20, kTile + 20), 250);
    ASSERT_NE(view, nullptr);
    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 2; ++c) {
            ASSERT_NE(view->tiles[r][c], nullptr);
            EXPECT_EQ(view->tiles[r][c]->heights[0], 64 * r);
        }
    }
    EXPECT_EQ(view->tiles[2][2], nullptr);   // not in the map
    const MapFile::Tile& first = *view->tiles[0][0];
    ASSERT_EQ(first.lineCount, 2);
    EXPECT_EQ(first.lines[0].kind, 5);
    EXPECT_EQ(first.lines[1].points, 3);
    EXPECT_EQ(first.points[3].east, 16384);
    EXPECT_EQ(first.water, nullptr);
    EXPECT_NE(view->tiles[1][1]->water, nullptr);
}

TEST_F(MapFileTest, ReadsATileOnlyOnce)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    ASSERT_NE(map.view(at(960, 960), 250), nullptr);
    f.fileSystem.remove(kPath);
    const MapFile::View* view = map.view(at(965, 955), 100);
    ASSERT_NE(view, nullptr);
    EXPECT_NE(view->tiles[0][0], nullptr);
}

TEST_F(MapFileTest, UsesAWiderLevelAwayFromTheRoute)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    EXPECT_EQ(map.view(at(1900, 600), 250)->tiles[0][0]->heights[0], 0);
    EXPECT_EQ(map.view(at(-100, 600), 250)->tiles[1][1], nullptr);
    EXPECT_EQ(map.view(at(-100, 600), 250)->tiles[0][0]->heights[0], 200);
    EXPECT_EQ(map.view(at(600, 600), 1000)->tiles[0][0]->heights[0], 200);
    EXPECT_EQ(map.view(at(90000, 600), 250), nullptr);
}

TEST_F(MapFileTest, WalksAcrossTheWholeMap)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    for (int i = -40; i < 240; ++i) {
        const float d = 10.0f * static_cast<float>(i);
        for (float radius : { 50.0f, 250.0f, 5000.0f }) {
            const MapFile::View* view = map.view(at(d, 1900 - d), radius);
            ASSERT_NE(view, nullptr);
        }
    }
}

TEST_F(MapFileTest, RefusesADamagedFile)
{
    const std::string good = fixture();
    for (size_t size : { size_t(0), size_t(40), size_t(100), good.size() - 1 }) {
        f.fileSystem.seedFile(kPath, good.substr(0, size));
        EXPECT_FALSE(map.open("tiny.gpx")) << size;
        map.close();
    }
    for (size_t place : { 0, 4, 20, 30, 70 }) {
        std::string bad = good;
        bad[place] ^= 1;
        f.fileSystem.seedFile(kPath, bad);
        EXPECT_FALSE(map.open("tiny.gpx")) << place;
        map.close();
    }
}

TEST_F(MapFileTest, LeavesOutADamagedTile)
{
    std::string bad = fixture();
    const size_t first = *reinterpret_cast<const uint32_t*>(&bad[64 + 2 * 32]);
    bad[first + 100] ^= 1;
    f.fileSystem.seedFile(kPath, bad);
    ASSERT_TRUE(map.open("tiny.gpx"));
    const MapFile::View* view = map.view(at(kTile, kTile), 250);
    ASSERT_NE(view, nullptr);
    EXPECT_EQ(view->tiles[0][0], nullptr);
    EXPECT_NE(view->tiles[1][1], nullptr);
}

TEST_F(MapFileTest, SurvivesAnyDamage)
{
    const std::string good = fixture();
    uint32_t random = 1;
    for (int i = 0; i < 300; ++i) {
        std::string bad = good;
        for (int k = 0; k < 4; ++k) {
            random = random * 1664525u + 1013904223u;
            bad[(random >> 8) % (i % 2 ? 300 : bad.size())] = static_cast<char>(random >> 3);
        }
        f.fileSystem.seedFile(kPath, bad);
        map.close();
        map.open("tiny.gpx");
        paint(at(700, 700), 2, 0.3f);
    }
}

TEST_F(MapFileTest, NoticesAnotherFileInItsPlace)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    f.fileSystem.seedFile(kPath, fixture() + "x");
    const MapFile::View* view = map.view(at(960, 960), 250);
    ASSERT_NE(view, nullptr);
    EXPECT_EQ(view->tiles[0][0], nullptr);
}

TEST_F(MapFileTest, PaintsHeightsAndWater)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    // In the middle of the middle tile: water to the south-west.
    auto screen = paint(at(960, 960), 2, 0.0f);
    EXPECT_EQ(screen[240 * 130 + 110], rgb565(Color::CYAN_LIGHT));
    EXPECT_EQ(screen[240 * 130 + 130], rgb565(Color::CREAM));
    EXPECT_EQ(screen[240 * 110 + 110], rgb565(Color::CREAM));
    // Heading east, the south-west is to the right and behind.
    screen = paint(at(960, 960), 2, kEast);
    EXPECT_EQ(screen[240 * 130 + 130], rgb565(Color::CYAN_LIGHT));
    EXPECT_EQ(screen[240 * 130 + 110], rgb565(Color::CREAM));
    // Across the edge of two rows, 1280 m north
    screen = paint(at(960, 1280), 2, 0.0f);
    EXPECT_EQ(screen[240 * 115 + 120], rgb565(Color::LEMON));
    EXPECT_EQ(screen[240 * 125 + 120], rgb565(Color::CREAM));
    // Outside the circle nothing is painted.
    EXPECT_EQ(screen[0], 0);
}

TEST_F(MapFileTest, PaintsLinesWhereTheyAre)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    // 100 m south-east of the crossing: 41.6 pixels at this zoom
    const auto screen = paint(at(420, 220), 2, 0.0f);
    const uint16_t path = rgb565(Color::SIENNA_DARK);
    const uint16_t road = rgb565(Color::GRAY_DARK);
    EXPECT_EQ(screen[240 * 78 + 150], path);
    EXPECT_EQ(screen[240 * 150 + 78], road);
    EXPECT_EQ(screen[240 * 78 + 78], path);   // on top
    int across = 0;
    for (int x = 0; x < 240; ++x) {
        across += screen[240 * 150 + x] == road;
    }
    EXPECT_EQ(across, 5);
}

TEST_F(MapFileTest, StripsMakeTheSamePicture)
{
    ASSERT_TRUE(map.open("tiny.gpx"));
    for (float heading : { 0.0f, 0.7f, 2.0f, 4.0f }) {
        const auto whole = paint(at(420, 420), 2, heading, 240);
        EXPECT_EQ(paint(at(420, 420), 2, heading, 30), whole);
        EXPECT_EQ(paint(at(420, 420), 2, heading, 7), whole);
    }
}
