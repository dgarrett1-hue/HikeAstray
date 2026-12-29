#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "KernelTestDoubles.hpp"
#include "RouteLibrary.hpp"

using SDK::TestSupport::KernelFixture;

namespace
{

const std::string kGood = R"(<gpx><trk><trkseg><trkpt lat="47" lon="8"/><trkpt lat="47.01" lon="8"/></trkseg></trk></gpx>)";

RouteLoad load(RouteLibrary& library, const char* name)
{
    library.startLoading(name);
    for (int i = 0; i < 10000 && library.state() == RouteLoad::Loading; ++i) {
        library.continueLoading();
    }
    return library.state();
}

} // namespace

TEST(RouteLibrary, ListsOnlyGpxFilesInOrder)
{
    KernelFixture f;
    for (const char* name : { "zebra.gpx", "Alps.GPX", "beach.gpx", "notes.txt", "._Alps.GPX", ".gpx", "gpx" }) {
        f.fileSystem.seedFile(std::string("Routes/") + name, kGood);
    }
    f.fileSystem.seedFile("Routes/folder.gpx/inside.gpx", kGood);
    f.fileSystem.seedFile("elsewhere.gpx", kGood);
    f.fileSystem.seedFile("Routes/" + std::string(Settings::kRouteFileSize, 'x') + ".gpx", kGood);

    RouteLibrary library(f.kernel);
    library.scan();
    std::vector<std::string> names;
    for (size_t i = 0; i < library.count(); ++i) {
        names.push_back(library.name(i));
    }
    EXPECT_EQ(names, (std::vector<std::string>{ "Alps.GPX", "beach.gpx", "zebra.gpx" }));
}

TEST(RouteLibrary, KeepsTheFirstNamesOfAFullFolder)
{
    KernelFixture f;
    for (int i = 79; i >= 0; --i) {
        f.fileSystem.seedFile("Routes/r" + std::to_string(100 + i) + ".gpx", kGood);
    }
    RouteLibrary library(f.kernel);
    library.scan();
    ASSERT_EQ(library.count(), RouteLibrary::kMaxFiles);
    EXPECT_STREQ(library.name(0), "r100.gpx");
    EXPECT_STREQ(library.name(49), "r149.gpx");
}

TEST(RouteLibrary, CreatesTheFolderAndListsItEmpty)
{
    KernelFixture f;
    RouteLibrary library(f.kernel);
    library.scan();
    EXPECT_EQ(library.count(), 0u);
    ASSERT_TRUE(library.createFolder());
    ASSERT_TRUE(library.createFolder());
    EXPECT_TRUE(f.fileSystem.exist("Routes"));
}

TEST(RouteLibrary, LoadsARouteAndUnloadsIt)
{
    KernelFixture f;
    f.fileSystem.seedFile("Routes/a.gpx", kGood);
    RouteLibrary library(f.kernel);
    ASSERT_EQ(load(library, "a.gpx"), RouteLoad::Ready);
    EXPECT_NEAR(library.route().lengthM(), 1112.0f, 1.0f);
    EXPECT_EQ(load(library, ""), RouteLoad::None);
    EXPECT_FALSE(library.route().isUsable());
}

TEST(RouteLibrary, LoadsFilesOfAnySizeAroundTheReadBuffer)
{
    KernelFixture f;
    RouteLibrary library(f.kernel);
    for (size_t size : { 2047, 2048, 2049, 4096, 50000 }) {
        SCOPED_TRACE(size);
        std::string text = kGood;
        text.insert(text.size() - 6, std::string(size - text.size(), ' '));
        f.fileSystem.seedFile("Routes/a.gpx", text);
        EXPECT_EQ(load(library, "a.gpx"), RouteLoad::Ready);
    }
}

TEST(RouteLibrary, SaysWhyAFileCannotBeUsed)
{
    KernelFixture f;
    f.fileSystem.seedFile("Routes/cut.gpx", kGood.substr(0, kGood.size() - 10));
    f.fileSystem.seedFile("Routes/empty.gpx", "");
    f.fileSystem.seedFile("Routes/wpt.gpx", R"(<gpx><wpt lat="1" lon="1"/></gpx>)");
    f.fileSystem.seedFile("Routes/good.gpx", kGood);
    RouteLibrary library(f.kernel);
    EXPECT_EQ(load(library, "missing.gpx"), RouteLoad::NotFound);
    EXPECT_EQ(load(library, "cut.gpx"), RouteLoad::Incomplete);
    EXPECT_EQ(load(library, "empty.gpx"), RouteLoad::Incomplete);
    EXPECT_EQ(load(library, "wpt.gpx"), RouteLoad::NoRoute);
    // A bad file leaves nothing behind that stops the next.
    EXPECT_EQ(load(library, "good.gpx"), RouteLoad::Ready);
}
