/**
 ******************************************************************************
 * @file    MainScreen.cpp
 * @brief   Pre-activity menu (see MainScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/MainScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"
#include "gui/Format.hpp"

using namespace SDK::GUI;

namespace
{
using Style = WheelMenu::Item::Style;

/// Width for the route's name under the Route item.
constexpr int32_t kRouteTipW = 170;
} // namespace

MainScreen::MainScreen(Model& model)
    : Screen(model)
{
}

void MainScreen::build()
{
    mItems[Menu::ID_START]    = { Style::Simple, "Start", nullptr, &poppins_semibold_35 };
    mItems[Menu::ID_ROUTE]    = { Style::Tip, "Route", nullptr, nullptr, mRouteTip };
    mItems[Menu::ID_SETTINGS] = { Style::Simple, "Settings" };

    mMenu      = std::make_unique<WheelMenu>(mRoot, mItems, Menu::ID_COUNT);
    // As in MainView::onAnimationMiddle: the lens and R1 hint change half way
    // through the slide, when the incoming item is about to take the centre.
    mMenu->setSlideMidCallback(
        [](void* ctx, uint16_t) { static_cast<MainScreen*>(ctx)->updateBackground(); }, this);
    mButtons   = std::make_unique<Widgets::Buttons>(mRoot);
    mTitle     = std::make_unique<Widgets::Title>(mRoot, mModel.title());
    mSensorRow = std::make_unique<Widgets::SensorStatusRow>(mRoot, 0, 52, 240, 24);

    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::AMBER, Widgets::Buttons::WHITE);
}

void MainScreen::onShow()
{
    onRouteLoad();
    mMenu->select(mModel.menu().get());
    mModel.menu().resetChildren();
    mModel.resetIdleTimer();
    onGpsFix(mModel.hasGpsFix());
    onAccessoryStatus(mModel.getAccessoryState(), "");
}

void MainScreen::onHide()
{
    mModel.menu().set(mMenu->selected());
}

void MainScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    switch (code) {
        case Btn::L1: mMenu->prev(); break;   // lens follows at the slide midpoint
        case Btn::L2: mMenu->next(); break;
        case Btn::R1: confirm(); break;
        case Btn::R2: mModel.exitApp(); break;
        default: break;
    }
}

void MainScreen::confirm()
{
    switch (mMenu->selected()) {
        case Menu::ID_START:
            if (!mGpsFix) {
                ScreenManager::instance().goTo(ScreenId::TrackStartConfirm);
            } else if (mModel.trackStart()) {
                // If the start can't be sent, stay: Start can be chosen again.
                ScreenManager::instance().goTo(ScreenId::Track);
            }
            break;
        case Menu::ID_ROUTE:
            ScreenManager::instance().goTo(ScreenId::RouteList);
            break;
        case Menu::ID_SETTINGS:
            ScreenManager::instance().goTo(ScreenId::MenuSettings);
            break;
        default:
            break;
    }
}

void MainScreen::updateBackground()
{
    // Start without a fix is greyed out and R1 hidden; everything else is live.
    const bool startBlocked = mMenu->selected() == Menu::ID_START && !mGpsFix;
    mMenu->setBackground(startBlocked ? Color::GRAY_DARK : Color::TEAL_DARK);
    mButtons->setR1(startBlocked ? Widgets::Buttons::NONE : Widgets::Buttons::AMBER);
}

void MainScreen::onIdleTimeout()
{
    if (mMenu->selected() != Menu::ID_START) {
        mModel.exitApp();
    }
}

void MainScreen::onGpsFix(bool acquired)
{
    mGpsFix = acquired;
    mSensorRow->setGps(Widgets::SensorStatusRow::gpsState(acquired));
    updateBackground();
}

void MainScreen::onAccessoryStatus(uint8_t state, const char* /*name*/)
{
    mSensorRow->setHr(Widgets::SensorStatusRow::hrState(state));
}

void MainScreen::onRouteLoad()
{
    const RouteLoad state = mModel.getRouteLoad();
    Fmt::routeChoice(mRouteTip, sizeof(mRouteTip), mModel, Theme::font(Theme::Font::Italic18), kRouteTipW);
    // Amber once a route is ready, as for an active alert; red if it can't be used.
    mItems[Menu::ID_ROUTE].tipColor = state == RouteLoad::Ready  ? Color::YELLOW_DARK
                                      : state > RouteLoad::Ready ? Color::RED
                                                                 : Color::TEAL;
    mMenu->refresh();
}

void MainScreen::onSettings(const Settings& /*settings*/)
{
    onRouteLoad();
}
