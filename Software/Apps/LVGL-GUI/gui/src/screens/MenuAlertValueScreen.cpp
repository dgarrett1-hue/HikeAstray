/**
 ******************************************************************************
 * @file    MenuAlertValueScreen.cpp
 * @brief   Alert value lists (see MenuAlertValueScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/MenuAlertValueScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/Format.hpp"

static_assert(static_cast<int>(Settings::Alerts::Time::ID_COUNT) <= static_cast<int>(Settings::Alerts::Distance::ID_COUNT) &&
                  static_cast<int>(Settings::OffRoute::ID_COUNT) <= static_cast<int>(Settings::Alerts::Distance::ID_COUNT),
              "the item arrays are sized for the distance list");

MenuAlertValueScreen::MenuAlertValueScreen(Model& model, Kind kind)
    : Screen(model)
    , mKind(kind)
{
}

uint16_t MenuAlertValueScreen::countOf(Kind kind)
{
    switch (kind) {
        case Kind::Distance: return static_cast<uint16_t>(DistanceMenu::ID_COUNT);
        case Kind::Time:     return static_cast<uint16_t>(TimeMenu::ID_COUNT);
        case Kind::OffRoute: break;
    }
    return static_cast<uint16_t>(OffRouteMenu::ID_COUNT);
}

void MenuAlertValueScreen::build()
{
    const uint16_t count = countOf(mKind);
    const bool imperial = mModel.isUnitsImperial();
    for (uint16_t i = 0; i < count; ++i) {
        if (mKind == Kind::Distance) {
            Fmt::alertDistance(mCenterTexts[i], sizeof(mCenterTexts[i]), static_cast<DistanceMenu::Id>(i), imperial);
            mItems[i] = { WheelMenu::Item::Style::Simple, mCenterTexts[i] };
        } else if (mKind == Kind::OffRoute) {
            Fmt::offRouteLimit(mCenterTexts[i], sizeof(mCenterTexts[i]), static_cast<OffRouteMenu::Id>(i), imperial);
            mItems[i] = { WheelMenu::Item::Style::Simple, mCenterTexts[i] };
        } else {
            // The selected item spells "minutes" out; the surrounding one keeps "min".
            Fmt::alertTime(mCenterTexts[i], sizeof(mCenterTexts[i]), static_cast<TimeMenu::Id>(i), true);
            Fmt::alertTime(mItemTexts[i], sizeof(mItemTexts[i]), static_cast<TimeMenu::Id>(i), false);
            mItems[i] = { WheelMenu::Item::Style::Simple, mCenterTexts[i], mItemTexts[i] };
        }
    }
    mMenu    = std::make_unique<WheelMenu>(mRoot, mItems, count);
    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::AMBER, Widgets::Buttons::WHITE);
    mTitle   = std::make_unique<Widgets::Title>(mRoot, mKind == Kind::Distance ? "DISTANCE"
                                                       : mKind == Kind::Time   ? "TIME"
                                                                               : "OFF ROUTE");
}

void MenuAlertValueScreen::onShow()
{
    const Settings& s = mModel.getSettings();
    mMenu->select(mKind == Kind::Distance ? static_cast<uint16_t>(s.alertDistanceId)
                  : mKind == Kind::Time   ? static_cast<uint16_t>(s.alertTimeId)
                                          : static_cast<uint16_t>(s.offRouteId));
    mModel.resetIdleTimer();
}

void MenuAlertValueScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    switch (code) {
        case Btn::L1: mMenu->prev(); break;
        case Btn::L2: mMenu->next(); break;
        case Btn::R1:
            save();
            ScreenManager::instance().goTo(mKind == Kind::Distance ? ScreenId::MenuAlertDistanceSaved
                                           : mKind == Kind::Time   ? ScreenId::MenuAlertTimeSaved
                                                                   : ScreenId::MenuOffRouteSaved);
            break;
        case Btn::R2:
            ScreenManager::instance().goTo(mKind == Kind::OffRoute ? ScreenId::MenuSettings : ScreenId::MenuAlerts);
            break;
        default:
            break;
    }
}

void MenuAlertValueScreen::save()
{
    Settings sett = mModel.getSettings();
    // Distance and time auto-laps are mutually exclusive.
    if (mKind == Kind::Distance) {
        sett.alertDistanceId = static_cast<DistanceMenu::Id>(mMenu->selected());
        if (sett.alertDistanceId != DistanceMenu::ID_OFF) {
            sett.alertTimeId = TimeMenu::ID_OFF;
        }
    } else if (mKind == Kind::OffRoute) {
        sett.offRouteId = static_cast<OffRouteMenu::Id>(mMenu->selected());
    } else {
        sett.alertTimeId = static_cast<TimeMenu::Id>(mMenu->selected());
        if (sett.alertTimeId != TimeMenu::ID_OFF) {
            sett.alertDistanceId = DistanceMenu::ID_OFF;
        }
    }
    mModel.saveSettings(sett);
}
