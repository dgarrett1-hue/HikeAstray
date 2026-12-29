/**
 ******************************************************************************
 * @file    TrackLapScreen.cpp
 * @brief   Lap popup (see TrackLapScreen.hpp).
 ******************************************************************************
 */

#include "gui/screens/TrackLapScreen.hpp"
#include "gui/screens/ScreenManager.hpp"
#include "gui/theme/Theme.hpp"
#include "gui/Format.hpp"
#include "gui/Strings.hpp"

namespace
{
constexpr uint32_t kDismissMs = 5000;
} // namespace

TrackLapScreen::TrackLapScreen(Model& model)
    : Screen(model)
{
}

TrackLapScreen::~TrackLapScreen()
{
    if (mDismiss) {
        lv_timer_delete(mDismiss);
    }
}

void TrackLapScreen::build()
{
    using F = Theme::Font;
    Theme::label(mRoot, F::Italic18, "Dist.", 18, 58, 100);
    mDistance = Theme::label(mRoot, F::SemiBold35, Strings::kNoValue, 18, 82, 100);
    Theme::vline(mRoot, 119, 84, 44);
    Theme::label(mRoot, F::Italic18, "Time", 122, 58, 100);
    mTime = Theme::label(mRoot, F::SemiBold35, "0:00", 122, 82, 100);
    Theme::hline(mRoot, 35, 127, 170);
    Theme::label(mRoot, F::Italic18, "Steps", 70, 137, 100);
    mSteps = Theme::label(mRoot, F::SemiBold40, "0", 35, 158, 170);
    mTitle = std::make_unique<Widgets::Title>(mRoot, "Lap");
}

void TrackLapScreen::onShow()
{
    showLap();
    mDismiss = lv_timer_create(&TrackLapScreen::dismissCb, kDismissMs, this);
    lv_timer_set_repeat_count(mDismiss, 1);
}

void TrackLapScreen::onHide()
{
    mModel.setLapFromPauseMenu(false);
}

void TrackLapScreen::onLapChanged(uint8_t /*lapEnd*/)
{
    showLap();
    if (mDismiss) {
        lv_timer_reset(mDismiss);
    }
}

void TrackLapScreen::showLap()
{
    mModel.resetIdleTimer();

    const Model::LapInfo& lap = mModel.getLap();
    char buf[16];

    snprintf(buf, sizeof(buf), "Lap %lu", static_cast<unsigned long>(lap.num + 1));
    mTitle->setText(buf);
    Fmt::distanceLap(buf, sizeof(buf), Fmt::distUnits(lap.distance, mModel.isUnitsImperial()));
    lv_label_set_text(mDistance, buf);
    Fmt::shortTime(buf, sizeof(buf), lap.time);
    lv_label_set_text(mTime, buf);
    snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(lap.steps));
    lv_label_set_text(mSteps, buf);
}

void TrackLapScreen::dismissCb(lv_timer_t* t)
{
    auto* self = static_cast<TrackLapScreen*>(lv_timer_get_user_data(t));
    self->mDismiss = nullptr;   // one-shot: LVGL deletes the timer after this call
    ScreenManager::instance().goTo(self->mModel.isLapFromPauseMenu() ? ScreenId::TrackAction
                                                                      : ScreenId::Track);
}
