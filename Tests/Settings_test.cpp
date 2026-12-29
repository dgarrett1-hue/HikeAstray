#include <gtest/gtest.h>

#include <cstring>

#include "KernelTestDoubles.hpp"
#include "SettingsSerializer.hpp"

using SDK::TestSupport::KernelFixture;

TEST(Settings, KeepsTheRouteAndDistance)
{
    KernelFixture f;
    SettingsSerializer serializer(f.kernel, "settings.json");
    Settings saved{};
    saved.offRouteId = Settings::OffRoute::ID_4;
    strcpy(saved.routeFile, "K\xC3\xB6nigssee & back (1).gpx");
    ASSERT_TRUE(serializer.save(saved));

    Settings loaded{};
    ASSERT_TRUE(serializer.load(loaded));
    EXPECT_EQ(loaded.offRouteId, Settings::OffRoute::ID_4);
    EXPECT_STREQ(loaded.routeFile, saved.routeFile);
}

TEST(Settings, DefaultsWithAFileFromBeforeRoutes)
{
    KernelFixture f;
    f.fileSystem.seedFile("settings.json", R"({"version":1,"phone_notif_en":false,"alert_distance_id":2,"alert_time_id":0})");
    SettingsSerializer serializer(f.kernel, "settings.json");
    Settings s{};
    ASSERT_TRUE(serializer.load(s));
    EXPECT_FALSE(s.phoneNotifEn);
    EXPECT_EQ(s.offRouteId, Settings::OffRoute::ID_DEFAULT);
    EXPECT_STREQ(s.routeFile, "");
}

TEST(Settings, IgnoresValuesOutOfRange)
{
    KernelFixture f;
    f.fileSystem.seedFile("settings.json",
        R"({"version":1,"off_route_id":77,"route_file":")" + std::string(300, 'a') + R"("})");
    SettingsSerializer serializer(f.kernel, "settings.json");
    Settings s{};
    ASSERT_TRUE(serializer.load(s));
    EXPECT_EQ(s.offRouteId, Settings::OffRoute::ID_DEFAULT);
    EXPECT_STREQ(s.routeFile, "");
}
