/**
 ******************************************************************************
 * @file    TrackActionScreen.cpp
 * @brief   Paused-activity menu (see TrackActionScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/TrackActionScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Assets.hpp"
#include "gui/Format.hpp"

namespace
{
constexpr uint32_t kCarouselPeriodMs = 3000;

using Style = WheelMenu::Item::Style;
const WheelMenu::Item kItems[App::MenuNav::TrackView::Action::ID_COUNT] = {
    { Style::Simple, "Resume" },
    { Style::Simple, "Mute Route", nullptr, &poppins_semibold_25 },   // fits "Unmute Route"
    { Style::Simple, "Lap" },
    { Style::Simple, "Summary" },
    { Style::Simple, "Save & End" },
    { Style::Simple, "Discard" },
};
} // namespace

TrackActionScreen::TrackActionScreen(Model& model)
    : Screen(model)
{
}

void TrackActionScreen::build()
{
    // Lap is taken only once per pause.
    mLapShown = !mModel.isPausedLapTaken();
    const bool offRoute = mModel.getTrackData().routePosition == RoutePosition::OffRoute;
    uint16_t count = 0;
    for (uint16_t item = 0; item < Menu::ID_COUNT; ++item) {
        if ((item == Menu::ID_LAP && !mLapShown) || (item == Menu::ID_MUTE_ROUTE && !offRoute)) {
            continue;
        }
        mItems[count] = kItems[item];
        if (item == Menu::ID_MUTE_ROUTE && mModel.getTrackData().routeMuted) {
            mItems[count].text = "Unmute Route";
        }
        mRows[count++] = item;
    }
    // Surrounding item text sits 6 px higher than the default (TrackActionView).
    mMenu    = std::make_unique<WheelMenu>(mRoot, mItems, count, -6);
    mButtons = std::make_unique<Widgets::Buttons>(mRoot);
    mButtons->set(Widgets::Buttons::NONE, Widgets::Buttons::NONE,
                  Widgets::Buttons::AMBER,
                  mLapShown ? Widgets::Buttons::AMBER : Widgets::Buttons::NONE);
    mPause    = std::make_unique<Widgets::PauseIndicator>(mRoot, 200);
    mCarousel = std::make_unique<Widgets::InfoCarousel>(mRoot, 40, 0);
    mCarousel->setPeriodMs(kCarouselPeriodMs);
    mCarousel->setCallback(&TrackActionScreen::carouselCb, this);
}

void TrackActionScreen::onShow()
{
    mIsImperial = mModel.isUnitsImperial();
    onTrackData(mModel.getTrackData());
    mModel.resetIdleTimer();
    // The menu remembers the item, not the row, as rows shift when an item
    // is left out; a left-out item selects the row above it.
    const uint16_t item = mModel.menu().track.action.get();
    uint16_t row = 0;
    for (uint16_t r = 1; r < mMenu->count() && itemAt(r) <= item; ++r) {
        row = r;
    }
    mMenu->select(row);
    mCarousel->setCount(5);
    mModel.trackPause();
}

void TrackActionScreen::onHide()
{
    mModel.menu().track.action.set(itemAt(mMenu->selected()));
}

void TrackActionScreen::onKey(uint8_t code)
{
    namespace Btn = SDK::GUI::Button;
    switch (code) {
        case Btn::L1: mMenu->prev(); break;
        case Btn::L2: mMenu->next(); break;

        // Save & End / Discard start a hold-to-confirm the
        // moment R1 goes down; the countdown screen runs while R1 stays held.
        case Btn::R1_PRESS:
            switch (itemAt(mMenu->selected())) {
                case Menu::ID_SAVE:
                    mModel.setHoldConfirmMode(Model::HoldConfirmMode::Finish);
                    ScreenManager::instance().goTo(ScreenId::TrackHoldConfirm);
                    break;
                case Menu::ID_DISCARD:
                    mModel.setHoldConfirmMode(Model::HoldConfirmMode::Discard);
                    ScreenManager::instance().goTo(ScreenId::TrackHoldConfirm);
                    break;
                default:
                    break;
            }
            break;

        case Btn::R1:
            switch (itemAt(mMenu->selected())) {
                case Menu::ID_RESUME:
                    mModel.trackResume();
                    ScreenManager::instance().goTo(ScreenId::Track);
                    break;
                case Menu::ID_MUTE_ROUTE:
                    toggleMute();
                    break;
                case Menu::ID_LAP:
                    mModel.saveLap();
                    break;
                case Menu::ID_SUMMARY:
                    ScreenManager::instance().goTo(ScreenId::TrackSummary);
                    break;
                default:
                    break;
            }
            break;

        // While Lap is shown. The lap screen shows once the Service has taken
        // the lap: it ignores a lap with nothing in it.
        case Btn::R2:
            if (mLapShown) {
                mModel.saveLap();
            }
            break;

        default:
            break;
    }
}

void TrackActionScreen::toggleMute()
{
    const bool mute = !mModel.getTrackData().routeMuted;
    mModel.muteRoute(mute);
    mItems[mMenu->selected()].text = mute ? "Unmute Route" : "Mute Route";
    mMenu->refresh();
}

void TrackActionScreen::onLapChanged(uint8_t /*lapEnd*/)
{
    mModel.setLapFromPauseMenu(true);
    ScreenManager::instance().goTo(ScreenId::TrackLap);
}

void TrackActionScreen::onTrackData(const Track::Data& data)
{
    mPause->setTime(data.totalTime);
    mAvgPace   = Fmt::paceUnits(data.avgPace, mIsImperial);
    mDistance  = Fmt::distUnits(data.distance, mIsImperial);
    mSteps     = data.steps;
    mAvgHr     = data.avgHR;
    mElevation = data.elevation;
    mCarousel->refresh();
}

void TrackActionScreen::carouselCb(void* user, int16_t index)
{
    static_cast<TrackActionScreen*>(user)->updateCarousel(index);
}

void TrackActionScreen::updateCarousel(int16_t index)
{
    char buf[16];
    switch (index) {
        case 0:
            mCarousel->setTitle("AVG. PACE");
            Fmt::pace(buf, sizeof(buf), mAvgPace);
            break;
        case 1:
            mCarousel->setTitle("DISTANCE");
            Fmt::distanceTotal(buf, sizeof(buf), mDistance);
            break;
        case 2:
            mCarousel->setTitle("STEPS");
            snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(mSteps));
            break;
        case 3:
            mCarousel->setTitle("AVG. HR");
            Fmt::heartRate(buf, sizeof(buf), mAvgHr);
            break;
        case 4:
            mCarousel->setTitle("ELEVATION");
            Fmt::elevation(buf, sizeof(buf), mElevation, mIsImperial);
            break;
        default:
            return;
    }
    mCarousel->setValue(buf);
}
