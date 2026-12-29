/**
 ******************************************************************************
 * @file    MenuAlertValueScreen.hpp
 * @brief   Alert value lists: the auto-lap distances (OFF, 1..10 km/mi) or
 *          times (OFF, 10..60 min), or the off-route distances.
 *
 * One class for the Hiking app's MenuDistanceView and MenuTimeView. Saving one
 * kind of alert switches the other off, as auto-laps are exclusive.
 ******************************************************************************
 */

#ifndef MENU_ALERT_VALUE_SCREEN_HPP
#define MENU_ALERT_VALUE_SCREEN_HPP

#include <memory>

#include "gui/screens/Screen.hpp"
#include "gui/widgets/Widgets.hpp"
#include "gui/widgets/WheelMenu.hpp"

class MenuAlertValueScreen : public Screen
{
public:
    enum class Kind : uint8_t { Distance, Time, OffRoute };

    MenuAlertValueScreen(Model& model, Kind kind);

    void onShow() override;
    void onKey(uint8_t code) override;
    /// Idle on a menu screen leaves the app, as the TouchGFX presenter does.
    void onIdleTimeout() override { mModel.exitApp(); }

protected:
    void build() override;

private:
    using DistanceMenu = Settings::Alerts::Distance;
    using TimeMenu     = Settings::Alerts::Time;
    using OffRouteMenu = Settings::OffRoute;
    static constexpr uint16_t kMaxCount = DistanceMenu::ID_COUNT;   // the longest list

    static uint16_t countOf(Kind kind);
    void save();

    Kind mKind;
    WheelMenu::Item mItems[kMaxCount] {};
    char mCenterTexts[kMaxCount][16] {};
    char mItemTexts[kMaxCount][16] {};

    std::unique_ptr<Widgets::Title>   mTitle;
    std::unique_ptr<Widgets::Buttons> mButtons;
    std::unique_ptr<WheelMenu>        mMenu;
};

#endif // MENU_ALERT_VALUE_SCREEN_HPP
